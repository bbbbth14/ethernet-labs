/* Lab 5: build one ARP request byte by byte and send it with a raw socket.
 * Usage: ./arp_raw <interface> <my ip> <target ip>      (needs CAP_NET_RAW) */
#include <arpa/inet.h>
#include <errno.h>
#include <linux/if_ether.h>
#include <linux/if_packet.h>
#include <net/if.h>
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

/* Exactly the 42 bytes on the wire. packed: the compiler must not add padding. */
struct arp_frame {
    uint8_t  dst[6];        /*  0 Ethernet: destination MAC */
    uint8_t  src[6];        /*  6 Ethernet: source MAC      */
    uint16_t type;          /* 12 EtherType, 0x0806 = ARP   */
    uint16_t htype;         /* 14 1 = Ethernet              */
    uint16_t ptype;         /* 16 0x0800 = IPv4             */
    uint8_t  hlen;          /* 18 MAC length = 6            */
    uint8_t  plen;          /* 19 IP length = 4             */
    uint16_t oper;          /* 20 1 = request, 2 = reply    */
    uint8_t  sha[6];        /* 22 sender MAC                */
    uint8_t  spa[4];        /* 28 sender IP                 */
    uint8_t  tha[6];        /* 32 target MAC                */
    uint8_t  tpa[4];        /* 38 target IP                 */
} __attribute__((packed));
_Static_assert(sizeof(struct arp_frame) == 42, "ARP frame must be 42 bytes");

static void dump(const char *title, const uint8_t *p, size_t n)
{
    printf("%s (%zu bytes)", title, n);
    for (size_t i = 0; i < n; i++)
        printf("%s%02x", i % 14 ? " " : "\n   ", p[i]);
    puts("");
}

static double ms(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e3 + (double)t.tv_nsec / 1e6;
}

int main(int argc, char **argv)
{
    struct arp_frame f;
    struct ifreq ifr;
    struct in_addr me, target;

    if (argc != 4 || strlen(argv[1]) >= IFNAMSIZ || inet_pton(AF_INET, argv[2], &me) != 1 ||
        inet_pton(AF_INET, argv[3], &target) != 1) {
        fprintf(stderr, "usage: %s <interface> <my ip> <target ip>\n", argv[0]);
        return 2;
    }

    /* SOCK_RAW: we supply the Ethernet header too. ETH_P_ARP: receive only ARP. */
    int fd = socket(AF_PACKET, SOCK_RAW, htons(ETH_P_ARP));
    if (fd < 0) {
        perror("socket");
        if (errno == EPERM) fprintf(stderr, "run with sudo, or give the program cap_net_raw\n");
        return 1;
    }

    /* Ask the driver for the interface number and its MAC address. */
    memset(&ifr, 0, sizeof ifr);
    strcpy(ifr.ifr_name, argv[1]);
    if (ioctl(fd, SIOCGIFINDEX, &ifr) < 0) { perror("SIOCGIFINDEX"); return 1; }
    struct sockaddr_ll ll = { .sll_family = AF_PACKET, .sll_protocol = htons(ETH_P_ARP),
                              .sll_ifindex = ifr.ifr_ifindex, .sll_halen = 6 };
    if (ioctl(fd, SIOCGIFHWADDR, &ifr) < 0) { perror("SIOCGIFHWADDR"); return 1; }
    if (bind(fd, (struct sockaddr *)&ll, sizeof ll) < 0) { perror("bind"); return 1; }

    memset(&f, 0, sizeof f);
    memset(f.dst, 0xff, 6);                         /* broadcast */
    memcpy(f.src, ifr.ifr_hwaddr.sa_data, 6);
    f.type  = htons(ETH_P_ARP);                     /* network order: 08 06 */
    f.htype = htons(1);
    f.ptype = htons(ETH_P_IP);
    f.hlen  = 6;
    f.plen  = 4;
    f.oper  = htons(1);
    memcpy(f.sha, f.src, 6);
    memcpy(f.spa, &me, 4);                          /* inet_pton already gave network order */
    memcpy(f.tpa, &target, 4);                      /* tha stays 0: that is the question */
    memset(ll.sll_addr, 0xff, 6);

    dump("sent", (uint8_t *)&f, sizeof f);

    for (int attempt = 1; attempt <= 3; attempt++) {
        double t0 = ms(), left;
        if (sendto(fd, &f, sizeof f, 0, (struct sockaddr *)&ll, sizeof ll) != (ssize_t)sizeof f) {
            perror("sendto");
            return 1;
        }
        while ((left = 1000 - (ms() - t0)) > 0) {
            uint8_t buf[1514];
            struct arp_frame r;
            struct pollfd p = { .fd = fd, .events = POLLIN };
            if (poll(&p, 1, (int)left + 1) <= 0) break;
            ssize_t n = recv(fd, buf, sizeof buf, 0);
            if (n < (ssize_t)sizeof r) continue;
            memcpy(&r, buf, sizeof r);
            /* Other ARP traffic arrives here too: keep only the answer to our question. */
            if (r.oper != htons(2) || memcmp(r.spa, &target, 4) || memcmp(r.tha, f.src, 6)) continue;
            dump("received", buf, (size_t)n);
            printf("%s is at %02x:%02x:%02x:%02x:%02x:%02x (%.2f ms)\n", argv[3], r.sha[0], r.sha[1],
                   r.sha[2], r.sha[3], r.sha[4], r.sha[5], ms() - t0);
            close(fd);
            return 0;
        }
        printf("no answer, attempt %d of 3\n", attempt);
    }
    close(fd);
    return 1;
}
