/* Lab 7: diagnostic tester, runs on the laptop.  Usage: ./tester <interface number> [noroute]
 * Finds the ECU by multicast, opens TCP, activates routing, then sends UDS requests. */
#include "doip.h"
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

static double ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

static int receive(int fd, unsigned *type, uint8_t *p, uint32_t *len)
{
    uint8_t h[DOIP_HDR];
    if (read_full(fd, h, sizeof h) <= 0) return -1;
    *type = get16(h + 2);
    *len = get32(h + 4);
    if (!doip_header_ok(h) || *len > DOIP_MAX) return -1;
    return *len == 0 || read_full(fd, p, *len) > 0 ? 0 : -1;
}

static int ask(int fd, const char *name, const uint8_t *q, size_t n)
{
    uint8_t m[64], p[DOIP_MAX];
    unsigned type;
    uint32_t len;

    put16(m, TESTER_ADDR); put16(m + 2, ECU_ADDR);
    memcpy(m + 4, q, n);
    printf("\n%s\n", name);
    hex("  request  :", q, n);
    double t0 = ms();
    if (doip_send(fd, T_DIAG, m, (uint32_t)n + 4) < 0) return -1;
    do {
        if (receive(fd, &type, p, &len) < 0) { puts("  connection closed"); return -1; }
        if (type == T_DIAG_ACK) puts("  DoIP ack : 0x8002, message arrived");
        else if (type == T_DIAG_NACK && len >= 5) { printf("  DoIP nack: 0x8003, code 0x%02x\n", p[4]); return 0; }
        else if (type != T_DIAG || len < 5) { printf("  unexpected type 0x%04x\n", type); return -1; }
    } while (type != T_DIAG);
    double dt = ms() - t0;
    hex("  response :", p + 4, len - 4);
    printf("  time     : %.1f ms\n", dt);
    if (p[4] == 0x7f && len >= 7) printf("  negative, code 0x%02x\n", p[6]);
    else if (p[4] == 0x62 && len == 24) printf("  VIN = %.17s\n", (char *)p + 7);
    else if (p[4] == 0x62 && len == 11) printf("  uptime = %u s\n", (unsigned)get32(p + 7));
    return 0;
}

int main(int argc, char **argv)
{
    uint8_t m[DOIP_HDR], b[DOIP_MAX];
    char text[INET6_ADDRSTRLEN];
    struct sockaddr_in6 all = { .sin6_family = AF_INET6, .sin6_port = htons(DOIP_PORT) }, ecu;
    socklen_t el = sizeof ecu;
    struct timeval t = { 2, 0 };
    unsigned type, ifn = argc > 1 ? (unsigned)atoi(argv[1]) : 0;
    uint32_t len;

    if (ifn == 0) { fprintf(stderr, "usage: %s <interface number> [noroute]\n", argv[0]); return 2; }
    int u = socket(AF_INET6, SOCK_DGRAM, 0);
    inet_pton(AF_INET6, "ff02::1", &all.sin6_addr);  /* every device on this cable */
    all.sin6_scope_id = ifn;
    setsockopt(u, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
    setsockopt(u, IPPROTO_IPV6, IPV6_MULTICAST_IF, &ifn, sizeof ifn);
    doip_header(m, T_VEHICLE_REQ, 0);
    if (sendto(u, m, sizeof m, 0, (struct sockaddr *)&all, sizeof all) < 0) { perror("sendto"); return 1; }
    ssize_t n = recvfrom(u, b, sizeof b, 0, (struct sockaddr *)&ecu, &el);
    if (n < DOIP_HDR + 32 || !doip_header_ok(b) || get16(b + 2) != T_VEHICLE_ANN) { puts("no ECU answered"); return 1; }
    printf("found ECU %04x, VIN %.17s, at %s\n", get16(b + 25), (char *)b + 8,
           inet_ntop(AF_INET6, &ecu.sin6_addr, text, sizeof text));
    close(u);

    int fd = socket(AF_INET6, SOCK_STREAM, 0);
    ecu.sin6_port = htons(DOIP_PORT);
    ecu.sin6_scope_id = ifn;
    if (connect(fd, (struct sockaddr *)&ecu, sizeof ecu) < 0) { perror("connect"); return 1; }
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);

    if (argc < 3) {
        uint8_t r[7] = { TESTER_ADDR >> 8, TESTER_ADDR & 0xff, 0x00 };
        if (doip_send(fd, T_ROUTE_REQ, r, sizeof r) < 0 || receive(fd, &type, b, &len) < 0 ||
            type != T_ROUTE_RES || len < 9) { puts("no routing answer"); return 1; }
        printf("routing activation: code 0x%02x%s\n", b[4], b[4] == 0x10 ? " (ok)" : "");
        if (b[4] != 0x10) return 1;
    }
    if (ask(fd, "Extended session (0x10 03)", (uint8_t[]){ 0x10, 0x03 }, 2) < 0 || argc >= 3) return 0;
    ask(fd, "Read VIN (0x22 F190)", (uint8_t[]){ 0x22, 0xf1, 0x90 }, 3);
    ask(fd, "Read uptime (0x22 0100)", (uint8_t[]){ 0x22, 0x01, 0x00 }, 3);
    ask(fd, "Read an unknown id (0x22 1234)", (uint8_t[]){ 0x22, 0x12, 0x34 }, 3);
    ask(fd, "Service the ECU does not have (0x27 01)", (uint8_t[]){ 0x27, 0x01 }, 2);
    close(fd);
    return 0;
}
