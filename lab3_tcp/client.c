/* Lab 3: TCP client, runs on the laptop.  Usage: ./client <ip> <port> <message> */
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    char buf[512];
    struct sockaddr_in a = { .sin_family = AF_INET };

    if (argc != 4 || inet_pton(AF_INET, argv[1], &a.sin_addr) != 1) {
        fprintf(stderr, "usage: %s <ip> <port> <message>\n", argv[0]);
        return 2;
    }
    a.sin_port = htons((unsigned short)atoi(argv[2]));

    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return 1; }
    if (connect(fd, (struct sockaddr *)&a, sizeof a) < 0) {   /* SYN, SYN-ACK, ACK */
        perror("connect");                                    /* RST gives "refused" */
        return 1;
    }
    size_t len = strlen(argv[3]), got = 0;
    if (send(fd, argv[3], len, 0) != (ssize_t)len) { perror("send"); return 1; }

    /* TCP is a byte stream: one send() may arrive in several recv() calls. */
    while (got < len && got < sizeof buf - 1) {
        ssize_t n = recv(fd, buf + got, sizeof buf - 1 - got, 0);
        if (n < 0) { perror("recv"); return 1; }
        if (n == 0) { puts("server closed first"); break; }
        got += (size_t)n;
    }
    buf[got] = '\0';
    printf("reply: \"%s\"\n", buf);
    close(fd);
    return 0;
}
