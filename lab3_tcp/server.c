/* Lab 3: TCP server, runs on the BBB.  Usage: ./server [port]
 * Sends back each message in upper case. "quit" makes the SERVER close first. */
#include <arpa/inet.h>
#include <ctype.h>
#include <errno.h>
#include <netinet/tcp.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* send() may take only part of the data, so loop until all of it is queued. */
static int send_all(int fd, const char *p, size_t n)
{
    while (n > 0) {
        ssize_t k = send(fd, p, n, 0);
        if (k < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        p += k;
        n -= (size_t)k;
    }
    return 0;
}

static void serve(int fd)
{
    char buf[512];
    struct tcp_info ti;
    socklen_t len = sizeof ti;

    if (getsockopt(fd, IPPROTO_TCP, TCP_INFO, &ti, &len) == 0)
        printf("  mss=%u rtt=%u us cwnd=%u\n", ti.tcpi_snd_mss, ti.tcpi_rtt, ti.tcpi_snd_cwnd);

    for (;;) {
        ssize_t n = recv(fd, buf, sizeof buf, 0);   /* sleeps until data arrives */
        if (n == 0) {                               /* peer sent FIN */
            puts("  recv = 0: client closed first");
            return;
        }
        if (n < 0) {
            if (errno == EINTR)
                continue;
            perror("  recv");
            return;
        }
        printf("  recv = %zd bytes\n", n);
        if (n >= 4 && memcmp(buf, "quit", 4) == 0) {
            puts("  quit: server closes first");
            return;
        }
        for (ssize_t i = 0; i < n; i++)
            buf[i] = (char)toupper((unsigned char)buf[i]);
        if (send_all(fd, buf, (size_t)n) < 0) {
            perror("  send");
            return;
        }
    }
}

int main(int argc, char **argv)
{
    int port = argc > 1 ? atoi(argv[1]) : 5000;
    int one = 1;
    struct sockaddr_in a = { .sin_family = AF_INET, .sin_port = htons((uint16_t)port),
                             .sin_addr.s_addr = htonl(INADDR_ANY) };

    setvbuf(stdout, NULL, _IOLBF, 0);
    signal(SIGPIPE, SIG_IGN);                       /* send() to a dead peer returns EPIPE */

    int ls = socket(AF_INET, SOCK_STREAM, 0);
    if (ls < 0) { perror("socket"); return 1; }
    /* Without this, bind() fails with EADDRINUSE while an old connection is in TIME_WAIT. */
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (bind(ls, (struct sockaddr *)&a, sizeof a) < 0) { perror("bind"); return 1; }
    if (listen(ls, 5) < 0) { perror("listen"); return 1; }
    printf("listening on port %d\n", port);

    for (;;) {
        struct sockaddr_in c;
        socklen_t cl = sizeof c;
        int fd = accept(ls, (struct sockaddr *)&c, &cl);  /* kernel already did the handshake */
        if (fd < 0) { perror("accept"); continue; }
        printf("client %s:%d\n", inet_ntoa(c.sin_addr), ntohs(c.sin_port));
        serve(fd);
        close(fd);                                  /* sends FIN */
    }
}
