#include "server/server.h"
#include "server/matchmaking.h"
#include "server/player.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define HANDSHAKE_TIMEOUT_SEC 30
#define LISTEN_BACKLOG        16

static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

void srv_log(const char *fmt, ...)
{
    char ts[16];
    time_t now = time(NULL);
    struct tm tm_now;
    va_list ap;

    localtime_r(&now, &tm_now);
    strftime(ts, sizeof(ts), "%H:%M:%S", &tm_now);

    pthread_mutex_lock(&log_mutex);
    printf("[%s] ", ts);
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    printf("\n");
    fflush(stdout);
    pthread_mutex_unlock(&log_mutex);
}

static void set_recv_timeout(int fd, int seconds)
{
    struct timeval tv = {.tv_sec = seconds, .tv_usec = 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
}

/* Thread per client nou: asteapta "HELLO <nume>", apoi il trimite la matchmaking. */
static void *handshake_thread(void *arg)
{
    player_t *p = arg;
    char line[EK_MAX_LINE_LEN];
    char cmd[16];
    const char *args;

    set_recv_timeout(p->conn.fd, HANDSHAKE_TIMEOUT_SEC);

    if (net_read_line(&p->conn, line, sizeof(line)) != 1 ||
        proto_split(line, cmd, sizeof(cmd), &args) != 0 ||
        strcmp(cmd, CMD_HELLO) != 0) {
        net_send_line(p->conn.fd, MSG_ERROR " Se astepta: HELLO <nume>");
        goto fail;
    }
    if (!proto_valid_name(args)) {
        net_send_line(p->conn.fd, MSG_ERROR " Nume invalid (1-%d caractere, fara spatii)",
                      EK_MAX_NAME_LEN);
        goto fail;
    }

    snprintf(p->name, sizeof(p->name), "%s", args);
    set_recv_timeout(p->conn.fd, 0); /* fara timeout de acum incolo */
    net_send_line(p->conn.fd, MSG_WELCOME " %s", p->name);
    srv_log("Jucator identificat: %s (fd=%d)", p->name, p->conn.fd);

    matchmaking_add(p);
    return NULL;

fail:
    srv_log("Handshake esuat (fd=%d)", p->conn.fd);
    net_close(&p->conn);
    free(p);
    return NULL;
}

int server_run(uint16_t port)
{
    struct sockaddr_in addr;
    int opt = 1;
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);

    if (listen_fd < 0) {
        perror("socket");
        return -1;
    }
    setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(listen_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind");
        close(listen_fd);
        return -1;
    }
    if (listen(listen_fd, LISTEN_BACKLOG) < 0) {
        perror("listen");
        close(listen_fd);
        return -1;
    }
    srv_log("Server pornit pe portul %u", (unsigned)port);

    for (;;) {
        struct sockaddr_in client_addr;
        socklen_t len = sizeof(client_addr);
        pthread_t tid;
        player_t *p;
        int fd = accept(listen_fd, (struct sockaddr *)&client_addr, &len);

        if (fd < 0) {
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        srv_log("Conexiune noua de la %s:%u (fd=%d)", inet_ntoa(client_addr.sin_addr),
                (unsigned)ntohs(client_addr.sin_port), fd);

        p = calloc(1, sizeof(*p));
        if (p == NULL) {
            close(fd);
            continue;
        }
        net_conn_init(&p->conn, fd);

        if (pthread_create(&tid, NULL, handshake_thread, p) != 0) {
            perror("pthread_create");
            net_close(&p->conn);
            free(p);
            continue;
        }
        pthread_detach(tid);
    }
}
