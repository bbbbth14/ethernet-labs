/* DoIP (ISO 13400-2) pieces shared by the ECU and the tester. */
#ifndef DOIP_H
#define DOIP_H
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

#define DOIP_PORT     13400
#define DOIP_VERSION  0x02          /* ISO 13400-2:2012 */
#define DOIP_HDR      8
#define DOIP_MAX      4096          /* largest payload we accept */
#define ECU_ADDR      0x1001
#define TESTER_ADDR   0x0E00

enum {
    T_NACK = 0x0000, T_VEHICLE_REQ = 0x0001, T_VEHICLE_ANN = 0x0004,
    T_ROUTE_REQ = 0x0005, T_ROUTE_RES = 0x0006,
    T_DIAG = 0x8001, T_DIAG_ACK = 0x8002, T_DIAG_NACK = 0x8003
};

static inline void put16(uint8_t *p, unsigned v) { p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v; }
static inline unsigned get16(const uint8_t *p) { return (unsigned)p[0] << 8 | p[1]; }
static inline uint32_t get32(const uint8_t *p) { return (uint32_t)get16(p) << 16 | get16(p + 2); }

/* Header: version, inverted version, type (2 bytes), payload length (4 bytes), big endian. */
static inline void doip_header(uint8_t *p, unsigned type, uint32_t len)
{
    p[0] = DOIP_VERSION;
    p[1] = (uint8_t)~DOIP_VERSION;
    put16(p + 2, type);
    put16(p + 4, len >> 16);
    put16(p + 6, len & 0xffff);
}

static inline int doip_header_ok(const uint8_t *p) { return (p[0] ^ p[1]) == 0xff; }

/* TCP is a byte stream: loop until exactly n bytes arrived. 1 = ok, 0 = closed, -1 = error. */
static inline int read_full(int fd, uint8_t *p, size_t n)
{
    while (n > 0) {
        ssize_t k = recv(fd, p, n, 0);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) return (int)k;
        p += k;
        n -= (size_t)k;
    }
    return 1;
}

static inline int doip_send(int fd, unsigned type, const uint8_t *data, uint32_t len)
{
    uint8_t m[DOIP_HDR + DOIP_MAX];
    size_t off = 0, n = DOIP_HDR + (size_t)len;
    if (len > DOIP_MAX) return -1;
    doip_header(m, type, len);
    memcpy(m + DOIP_HDR, data, len);
    while (off < n) {
        ssize_t k = send(fd, m + off, n - off, 0);
        if (k < 0 && errno == EINTR) continue;
        if (k <= 0) return -1;
        off += (size_t)k;
    }
    return 0;
}

static inline void hex(const char *t, const uint8_t *p, size_t n)
{
    printf("%s", t);
    for (size_t i = 0; i < n; i++) printf(" %02x", p[i]);
    puts("");
}
#endif
