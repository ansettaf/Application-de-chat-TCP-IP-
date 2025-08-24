// client.c - Simple TCP chat client using select()
// Build: gcc client.c -o client
// Run:   ./client <server_ip> <port> <nickname>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/select.h>

#define MAX_INPUT 1024

static void die(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <server_ip> <port> <nickname>\n", argv[0]);
        return 1;
    }

    const char *server_ip = argv[1];
    int port = atoi(argv[2]);
    const char *nick = argv[3];

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) die("socket");

    struct sockaddr_in srv = {0};
    srv.sin_family = AF_INET;
    srv.sin_port = htons(port);
    if (inet_pton(AF_INET, server_ip, &srv.sin_addr) <= 0)
        die("inet_pton");

    if (connect(sock, (struct sockaddr*)&srv, sizeof(srv)) < 0)
        die("connect");

    // Send nickname as first line
    send(sock, nick, strlen(nick), 0);
    send(sock, "\n", 1, 0);

    printf("Connected to %s:%d as '%s'\n", server_ip, port, nick);
    printf("Type messages and press Enter. Commands: /who  |  /me <action>  |  Ctrl+C to quit\n");

    fd_set rset;
    int maxfd = (sock > STDIN_FILENO ? sock : STDIN_FILENO);

    while (1) {
        FD_ZERO(&rset);
        FD_SET(STDIN_FILENO, &rset);
        FD_SET(sock, &rset);

        int nready = select(maxfd + 1, &rset, NULL, NULL, NULL);
        if (nready < 0) {
            if (errno == EINTR) continue;
            die("select");
        }

        // Incoming data from server
        if (FD_ISSET(sock, &rset)) {
            char buf[MAX_INPUT + 1];
            ssize_t n = recv(sock, buf, MAX_INPUT, 0);
            if (n <= 0) {
                printf("\nDisconnected from server.\n");
                break;
            }
            buf[n] = '\0';
            fputs(buf, stdout);
            fflush(stdout);
        }

        // User input
        if (FD_ISSET(STDIN_FILENO, &rset)) {
            char line[MAX_INPUT];
            if (!fgets(line, sizeof(line), stdin)) {
                // EOF (Ctrl+D) -> close
                break;
            }
            // send as-is (ensure newline)
            if (send(sock, line, strlen(line), 0) < 0) {
                perror("send");
                break;
            }
        }
    }

    close(sock);
    return 0;
}

