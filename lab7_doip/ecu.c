/* Lab 7: a small ECU that speaks DoIP and UDS. Runs on the BBB.  Usage: ./ecu [nagle]
 * UDP 13400: answers "who is there?".  TCP 13400: routing activation, then diagnostics. */
#include "doip.h"
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>

static const char VIN[] = "TESTBBB0000000001";      /* 17 characters, invented */
static const uint8_t EID[6] = { 0x84, 0xeb, 0x18, 0xed, 0x67, 0x27 };   /* normally the MAC */

static size_t negative(uint8_t *out, uint8_t sid, uint8_t code)
{
    out[0] = 0x7f; out[1] = sid; out[2] = code;
    return 3;
}

/* UDS: request in, response out. Returns 0 when no response must be sent. */
static size_t uds(const uint8_t *q, size_t n, uint8_t *out)
{
    unsigned did;

    switch (q[0]) {
    case 0x10:                                      /* DiagnosticSessionControl */
        if (n != 2) return negative(out, q[0], 0x13);
        if ((q[1] & 0x7f) != 1 && (q[1] & 0x7f) != 3) return negative(out, q[0], 0x12);
        if (q[1] & 0x80) return 0;
        memcpy(out, (uint8_t[]){ 0x50, q[1], 0x00, 0x32, 0x01, 0xf4 }, 6);  /* P2 50 ms, P2* 5 s */
        return 6;
    case 0x3e:                                      /* TesterPresent */
        if (n != 2) return negative(out, q[0], 0x13);
        if (q[1] & 0x7f) return negative(out, q[0], 0x12);
        if (q[1] & 0x80) return 0;                  /* "do not answer" bit */
        out[0] = 0x7e; out[1] = 0;
        return 2;
    case 0x22:                                      /* ReadDataByIdentifier */
        if (n != 3) return negative(out, q[0], 0x13);
        did = get16(q + 1);
        out[0] = 0x62; put16(out + 1, did);
        if (did == 0xf190) { memcpy(out + 3, VIN, 17); return 20; }
        if (did == 0x0100) {                        /* our own: seconds since power on */
            double up = 0;
            FILE *f = fopen("/proc/uptime", "r");
            if (!f || fscanf(f, "%lf", &up) != 1) { if (f) fclose(f); return negative(out, q[0], 0x22); }
            fclose(f);
            put16(out + 3, (uint32_t)up >> 16); put16(out + 5, (uint32_t)up & 0xffff);
            return 7;
        }
        return negative(out, q[0], 0x31);           /* requestOutOfRange */
    default:
        return negative(out, q[0], 0x11);           /* serviceNotSupported */
    }
}

static void udp_request(int fd)
{
    uint8_t b[64], m[DOIP_HDR + 32];
    struct sockaddr_in6 from;
    socklen_t fl = sizeof from;
    ssize_t n = recvfrom(fd, b, sizeof b, 0, (struct sockaddr *)&from, &fl);

    if (n != DOIP_HDR || !doip_header_ok(b) || get16(b + 2) != T_VEHICLE_REQ || get32(b + 4) != 0) return;
    doip_header(m, T_VEHICLE_ANN, 32);
    memcpy(m + 8, VIN, 17);
    put16(m + 25, ECU_ADDR);
    memcpy(m + 27, EID, 6);
    memcpy(m + 33, EID, 6);                         /* group id: same, we are alone */
    m[39] = 0;                                      /* no further action needed */
    if (sendto(fd, m, sizeof m, 0, (struct sockaddr *)&from, fl) < 0) perror("sendto");
    puts("UDP: answered a vehicle identification request");
}

/* One DoIP message. Returns 0 when the connection must be closed. */
static int tcp_message(int fd, unsigned *tester)
{
    uint8_t h[DOIP_HDR], p[DOIP_MAX], r[64];
    if (read_full(fd, h, sizeof h) <= 0) { puts("TCP: tester left"); return 0; }

    unsigned type = get16(h + 2);
    uint32_t len = get32(h + 4);
    if (!doip_header_ok(h)) { r[0] = 0x00; doip_send(fd, T_NACK, r, 1); return 0; }
    if (len > DOIP_MAX) { r[0] = 0x02; doip_send(fd, T_NACK, r, 1); return 0; }   /* never trust the length */
    if (read_full(fd, p, len) <= 0 && len) return 0;

    if (type == T_ROUTE_REQ) {
        if (len != 7 && len != 11) { r[0] = 0x04; doip_send(fd, T_NACK, r, 1); return 0; }
        unsigned src = get16(p);
        int ok = src >= 0x0e00 && src <= 0x0fff && p[2] == 0x00;
        memset(r, 0, 9);
        put16(r, src); put16(r + 2, ECU_ADDR);
        r[4] = ok ? 0x10 : (p[2] ? 0x06 : 0x00);    /* 0x10 = routing activated */
        printf("TCP: routing activation from %04x: %s\n", src, ok ? "ok" : "refused");
        if (doip_send(fd, T_ROUTE_RES, r, 9) < 0 || !ok) return 0;
        *tester = src;
        return 1;
    }
    if (type == T_DIAG) {
        if (len < 5) { r[0] = 0x04; doip_send(fd, T_NACK, r, 1); return 0; }
        unsigned src = get16(p), dst = get16(p + 2);
        put16(r, ECU_ADDR); put16(r + 2, src);
        if (*tester == 0 || src != *tester) {       /* no routing activation yet */
            r[4] = 0x02;
            puts("TCP: diagnostic message refused, routing is not active");
            doip_send(fd, T_DIAG_NACK, r, 5);
            return 0;
        }
        if (dst != ECU_ADDR) { r[4] = 0x03; return doip_send(fd, T_DIAG_NACK, r, 5) == 0; }
        r[4] = 0x00;
        if (doip_send(fd, T_DIAG_ACK, r, 5) < 0) return 0;      /* transport: message received */
        size_t n = uds(p + 4, len - 4, r + 4);                  /* application: the real answer */
        hex("UDS request: ", p + 4, len - 4);
        return n == 0 || doip_send(fd, T_DIAG, r, (uint32_t)n + 4) == 0;
    }
    r[0] = 0x01;                                    /* unknown payload type */
    return doip_send(fd, T_NACK, r, 1) == 0;
}

int main(int argc, char **argv)
{
    struct sockaddr_in6 a = { .sin6_family = AF_INET6, .sin6_port = htons(DOIP_PORT) };
    int one = 1, client = -1, nodelay = !(argc > 1 && strcmp(argv[1], "nagle") == 0);
    unsigned tester = 0;

    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN);
    int u = socket(AF_INET6, SOCK_DGRAM, 0), l = socket(AF_INET6, SOCK_STREAM, 0);
    if (u < 0 || l < 0) { perror("socket"); return 1; }
    setsockopt(l, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (bind(u, (struct sockaddr *)&a, sizeof a) < 0 || bind(l, (struct sockaddr *)&a, sizeof a) < 0 ||
        listen(l, 2) < 0) { perror("bind/listen"); return 1; }
    printf("ECU %04x ready on port %d\n", ECU_ADDR, DOIP_PORT);

    for (;;) {                                      /* one tester at a time; poll skips fd = -1 */
        struct pollfd p[3] = { { u, POLLIN, 0 }, { client < 0 ? l : -1, POLLIN, 0 }, { client, POLLIN, 0 } };
        if (poll(p, 3, -1) < 0) { if (errno == EINTR) continue; perror("poll"); return 1; }
        if (p[0].revents) udp_request(u);
        if (p[1].revents) {
            struct timeval t = { 2, 0 };            /* a half-sent message must not block us forever */
            client = accept(l, NULL, NULL);
            tester = 0;
            if (client >= 0) {
                setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &t, sizeof t);
                /* We send the ack and the answer as two small messages. With Nagle the second one
                 * waits for the tester's delayed TCP ACK, about 45 ms. Turn Nagle off. */
                setsockopt(client, IPPROTO_TCP, TCP_NODELAY, &nodelay, sizeof nodelay);
            }
        } else if (p[2].revents && !tcp_message(client, &tester)) {
            close(client);
            client = -1;
        }
    }
}
