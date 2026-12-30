/* Lab 4: client, runs on the laptop.  Usage: ./bench_client <ipv6 link-local> <interface number> <U|D|d|R> [echo count] */
#include <arpa/inet.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

static double now(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec / 1e9;
}

static int cmp(const void *a, const void *b)
{
    double x = *(const double *)a, y = *(const double *)b;
    return (x > y) - (x < y);
}

int main(int argc, char **argv)
{
    static char buf[65536];
    static double rtt[2000];
    struct sockaddr_in6 a = { .sin6_family = AF_INET6, .sin6_port = htons(5200) };
    unsigned long long bytes = 0;
    int one = 1;
    ssize_t n;

    int count = argc == 5 ? atoi(argv[4]) : 2000;

    if ((argc != 4 && argc != 5) || count < 1 || count > 2000 || inet_pton(AF_INET6, argv[1], &a.sin6_addr) != 1) {
        fprintf(stderr, "usage: %s <ipv6> <interface number> <U|D|d|R> [echo count, 1-2000]\n", argv[0]);
        return 2;
    }
    a.sin6_scope_id = (unsigned)atoi(argv[2]);
    signal(SIGPIPE, SIG_IGN);
    int fd = socket(AF_INET6, SOCK_STREAM, 0);
    if (fd < 0 || connect(fd, (struct sockaddr *)&a, sizeof a) < 0) { perror("connect"); return 1; }
    char mode = argv[3][0];
    if (send(fd, &mode, 1, 0) != 1) { perror("send"); return 1; }
    double t0 = now();

    if (mode == 'U') {
        while (now() - t0 < 6.0 && (n = send(fd, buf, sizeof buf, 0)) > 0) bytes += (unsigned long long)n;
    } else if (mode == 'R') {
        int k = 0;
        setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one);
        for (; k < count; k++) {
            double t = now();
            if (send(fd, "x", 1, 0) != 1 || recv(fd, buf, 1, 0) != 1) break;
            rtt[k] = (now() - t) * 1e6;
        }
        if (k == 0) { perror("echo"); return 1; }
        qsort(rtt, (size_t)k, sizeof rtt[0], cmp);
        printf("echo x%d: median %.0f us, 99%% %.0f us, max %.0f us\n", k, rtt[k / 2], rtt[k * 99 / 100], rtt[k - 1]);
        close(fd);
        return 0;
    } else {
        while ((n = recv(fd, buf, sizeof buf, 0)) > 0) bytes += (unsigned long long)n;
    }
    printf("%c: %.1f Mbit/s seen by the laptop\n", mode, (double)bytes * 8 / (now() - t0) / 1e6);
    close(fd);
    return 0;
}
