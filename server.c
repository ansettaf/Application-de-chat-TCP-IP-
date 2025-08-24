// server.c - Simple TCP chat server with select()
// Build: gcc server.c -o server
// Run:   ./server <port>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/select.h>
#include <netinet/in.h>

#define MAX_CLIENTS  FD_SETSIZE
#define MAX_NAME     32
#define MAX_MSG      1024

typedef struct {
    int fd;
    char name[MAX_NAME];
    struct sockaddr_in addr;
} client_t;

static void die(const char *msg) {
    perror(msg);
    exit(EXIT_FAILURE);
}

static void send_to(int fd, const char *s) {
    size_t len = strlen(s);
    ssize_t n = send(fd, s, len, 0);
    (void)n; // ignore short sends in this simple example
}

static void broadcast(client_t *clients, int sender_fd, const char *msg) {
    for (int i = 0; i < MAX_CLIENTS; ++i) {
        if (clients[i].fd > 0 && clients[i].fd != sender_fd) {
            send_to(clients[i].fd, msg);
        }
    }
}

static void format_and_broadcast(client_t *clients, int sender_fd, const char *name, const char *text) {
    char buf[MAX_NAME + 2 + MAX_MSG + 4];
    snprintf(buf, sizeof(buf), "%s: %s\n", name, text);
    broadcast(clients, sender_fd, buf);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <port>\n", argv[0]);
        return 1;
    }
    int port = atoi(argv[1]);

    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd < 0) die("socket");

    int opt = 1;
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
        die("setsockopt");

    struct sockaddr_in srv = {0};
    srv.sin_family = AF_INET;
    srv.sin_addr.s_addr = INADDR_ANY;
    srv.sin_port = htons(port);

    if (bind(listen_fd, (struct sockaddr*)&srv, sizeof(srv)) < 0)
        die("bind");

    if (listen(listen_fd, 16) < 0)
        die("listen");

    client_t clients[MAX_CLIENTS];
    for (int i = 0; i < MAX_CLIENTS; ++i) clients[i].fd = -1;

    printf("Chat server listening on port %d ...\n", port);

    fd_set allset, rset;
    FD_ZERO(&allset);
    FD_SET(listen_fd, &allset);
    int maxfd = listen_fd;

    while (1) {
        rset = allset;
        int nready = select(maxfd + 1, &rset, NULL, NULL, NULL);
        if (nready < 0) {
            if (errno == EINTR) continue;
            die("select");
        }

        // New connection?
        if (FD_ISSET(listen_fd, &rset)) {
            struct sockaddr_in cliaddr; socklen_t clilen = sizeof(cliaddr);
            int connfd = accept(listen_fd, (struct sockaddr*)&cliaddr, &clilen);
            if (connfd < 0) {
                perror("accept");
            } else {
                // find slot
                int idx = -1;
                for (int i = 0; i < MAX_CLIENTS; ++i) {
                    if (clients[i].fd < 0) { idx = i; break; }
                }
                if (idx == -1) {
                    const char *full = "Server full, try later.\n";
                    send(connfd, full, strlen(full), 0);
                    close(connfd);
                } else {
                    clients[idx].fd = connfd;
                    clients[idx].addr = cliaddr;
                    clients[idx].name[0] = '\0'; // not known yet
                    FD_SET(connfd, &allset);
                    if (connfd > maxfd) maxfd = connfd;
                    char ip[INET_ADDRSTRLEN];
                    inet_ntop(AF_INET, &cliaddr.sin_addr, ip, sizeof(ip));
                    printf("New connection fd=%d from %s:%d\n", connfd, ip, ntohs(cliaddr.sin_port));
                    const char *ask = "Welcome! Send your nickname as the first line.\n";
                    send(connfd, ask, strlen(ask), 0);
                }
            }
            if (--nready <= 0) continue;
        }

        // Client data
        for (int i = 0; i <= maxfd; ++i) {
            if (i == listen_fd) continue;
            if (!FD_ISSET(i, &rset)) continue;

            // find client by fd
            int cidx = -1;
            for (int k = 0; k < MAX_CLIENTS; ++k) {
                if (clients[k].fd == i) { cidx = k; break; }
            }
            if (cidx == -1) {
                // shouldn't happen
                char trash[512];
                recv(i, trash, sizeof(trash), 0);
                continue;
            }

            char buf[MAX_MSG + 1];
            ssize_t n = recv(i, buf, MAX_MSG, 0);
            if (n <= 0) {
                // disconnect
                if (clients[cidx].name[0]) {
                    char left[MAX_NAME + 32];
                    snprintf(left, sizeof(left), "*** %s left the chat ***\n", clients[cidx].name);
                    broadcast(clients, i, left);
                    printf("%s", left);
                } else {
                    printf("Client fd=%d disconnected.\n", i);
                }
                close(i);
                FD_CLR(i, &allset);
                clients[cidx].fd = -1;
                clients[cidx].name[0] = '\0';
            } else {
                buf[n] = '\0';
                // strip trailing \r\n
                for (ssize_t t = n - 1; t >= 0 && (buf[t] == '\n' || buf[t] == '\r'); --t)
                    buf[t] = '\0';

                if (clients[cidx].name[0] == '\0') {
                    // first line = nickname
                    strncpy(clients[cidx].name, buf, MAX_NAME - 1);
                    clients[cidx].name[MAX_NAME - 1] = '\0';
                    char joined[MAX_NAME + 32];
                    snprintf(joined, sizeof(joined), "*** %s joined the chat ***\n", clients[cidx].name);
                    broadcast(clients, i, joined);
                    send_to(i, "Nickname set. You can now chat.\n");
                    printf("%s", joined);
                } else {
                    // normal message
                    if (strcmp(buf, "/who") == 0) {
                        // list users to this client
                        send_to(i, "Online: ");
                        for (int k = 0; k < MAX_CLIENTS; ++k) {
                            if (clients[k].fd > 0 && clients[k].name[0]) {
                                send_to(i, clients[k].name);
                                send_to(i, " ");
                            }
                        }
                        send_to(i, "\n");
                    } else if (strncmp(buf, "/me ", 4) == 0) {
                        char line[MAX_NAME + 4 + MAX_MSG + 8];
                        snprintf(line, sizeof(line), "* %s %s\n", clients[cidx].name, buf + 4);
                        broadcast(clients, i, line);
                    } else {
                        format_and_broadcast(clients, i, clients[cidx].name, buf);
                    }
                }
            }
        }
    }
}

