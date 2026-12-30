/* Lab 4: throughput server, runs on the BBB.  Usage: ./bench_server [port]
 * The client sends one byte to choose the test:
 *   'U' laptop -> BBB    'D' BBB -> laptop, 64 KB writes
 *   'd' BBB -> laptop, 64 byte writes with TCP_NODELAY    'R' 1 byte echo
 * For each test it prints speed, CPU use, packets and interrupts of eth0. */
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define SECONDS 6.0

struct snap {
    double t;
    unsigned long long cpu[8], rxp, txp, irq_rx, irq_tx, drop, squeeze, retrans;
};

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static unsigned long long read_num(const char *path)
{
    unsigned long long v = 0;
    FILE *f = fopen(path, "r");
    if (f) {
        if (fscanf(f, "%llu", &v) != 1) v = 0;
        fclose(f);
    }
    return v;
}

static void take(struct snap *s)
{
    char line[1024];
    FILE *f;

    memset(s, 0, sizeof *s);
    if ((f = fopen("/proc/stat", "r"))) {           /* user nice system idle iowait irq softirq steal */
        if (fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu %llu", &s->cpu[0], &s->cpu[1], &s->cpu[2],
                   &s->cpu[3], &s->cpu[4], &s->cpu[5], &s->cpu[6], &s->cpu[7]) != 8)
            fprintf(stderr, "cannot read /proc/stat\n");
        fclose(f);
    }
    if ((f = fopen("/proc/interrupts", "r"))) {
        while (fgets(line, sizeof line, f)) {
            unsigned long long n;
            int hw;
            if (strstr(line, "4a100000.ethernet") && sscanf(line, " %*d: %llu INTC %d", &n, &hw) == 2) {
                if (hw == 41) s->irq_rx = n;
                if (hw == 42) s->irq_tx = n;
            }
        }
        fclose(f);
    }
    if ((f = fopen("/proc/net/softnet_stat", "r"))) {
        unsigned d, q;
        if (fscanf(f, "%*x %x %x", &d, &q) == 2) { s->drop = d; s->squeeze = q; }
        fclose(f);
    }
    if ((f = fopen("/proc/net/snmp", "r"))) {       /* RetransSegs is the 12th number of the Tcp line */
        while (fgets(line, sizeof line, f))
            if (sscanf(line, "Tcp: %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %*d %llu", &s->retrans) == 1)
                break;
        fclose(f);
    }
    s->rxp = read_num("/sys/class/net/eth0/statistics/rx_packets");
    s->txp = read_num("/sys/class/net/eth0/statistics/tx_packets");
    s->t = now();
}

static void report(const char *name, const struct snap *a, const struct snap *b, unsigned long long bytes)
{
    double dt = b->t - a->t, total = 0, c[8];
    unsigned long long rx = b->rxp - a->rxp, tx = b->txp - a->txp;
    unsigned long long ir = b->irq_rx - a->irq_rx, it = b->irq_tx - a->irq_tx;

    for (int i = 0; i < 8; i++) { c[i] = (double)(b->cpu[i] - a->cpu[i]); total += c[i]; }
    if (total <= 0) total = 1;
    printf("%-22s %6.1f Mbit/s | CPU busy %3.0f%% (user %.0f, system %.0f, irq %.0f, softirq %.0f)\n",
           name, (double)bytes * 8 / dt / 1e6, 100 * (total - c[3] - c[4]) / total, 100 * (c[0] + c[1]) / total,
           100 * c[2] / total, 100 * c[5] / total, 100 * c[6] / total);
    printf("   rx %.0f pkt/s, %.0f irq/s, %.1f pkt/irq | tx %.0f pkt/s, %.0f irq/s, %.1f pkt/irq | drop %llu, squeeze %llu, retrans %llu\n",
           (double)rx / dt, (double)ir / dt, ir ? (double)rx / (double)ir : 0.0,
           (double)tx / dt, (double)it / dt, it ? (double)tx / (double)it : 0.0,
           b->drop - a->drop, b->squeeze - a->squeeze, b->retrans - a->retrans);
}

int main(int argc, char **argv)
{
    static char buf[65536];
    int one = 1;
    struct sockaddr_in6 a = { .sin6_family = AF_INET6, .sin6_addr = IN6ADDR_ANY_INIT,
                              .sin6_port = htons((uint16_t)(argc > 1 ? atoi(argv[1]) : 5200)) };

    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN);
    int ls = socket(AF_INET6, SOCK_STREAM, 0);      /* also accepts IPv4 clients */
    if (ls < 0) { perror("socket"); return 1; }
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (bind(ls, (struct sockaddr *)&a, sizeof a) < 0 || listen(ls, 5) < 0) { perror("bind/listen"); return 1; }

    for (;;) {
        struct snap s0, s1;
        unsigned long long bytes = 0;
        char mode;
        ssize_t n;
        int fd = accept(ls, NULL, NULL);
        if (fd < 0) { perror("accept"); continue; }
        if (recv(fd, &mode, 1, 0) != 1) { close(fd); continue; }

        take(&s0);
        if (mode == 'U') {
            while ((n = recv(fd, buf, sizeof buf, 0)) > 0) bytes += (unsigned long long)n;
            take(&s1); report("laptop -> BBB", &s0, &s1, bytes);
        } else if (mode == 'D' || mode == 'd') {
            size_t chunk = mode == 'D' ? sizeof buf : 64;
            if (mode == 'd') setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
            while (now() - s0.t < SECONDS && (n = send(fd, buf, chunk, 0)) > 0) bytes += (unsigned long long)n;
            take(&s1); report(mode == 'D' ? "BBB -> laptop, 64 KB" : "BBB -> laptop, 64 B", &s0, &s1, bytes);
        } else if (mode == 'R') {
            setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
            while ((n = recv(fd, buf, 1, 0)) > 0 && send(fd, buf, 1, 0) == 1) bytes++;
            take(&s1); report("1 byte echo", &s0, &s1, bytes);
        }
        close(fd);
    }
}
