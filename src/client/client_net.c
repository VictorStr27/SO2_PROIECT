#include "client/client_net.h"
#include "common/protocol.h"

#include <netdb.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

int client_connect(const char *host, uint16_t port, net_conn_t *conn,
                   char *errmsg, size_t errmsg_size)
{
    struct addrinfo hints, *res, *ai;
    char port_str[8];
    int fd = -1;
    int rc;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    snprintf(port_str, sizeof(port_str), "%u", (unsigned)port);

    rc = getaddrinfo(host, port_str, &hints, &res);
    if (rc != 0) {
        snprintf(errmsg, errmsg_size, "Adresa invalida: %s", gai_strerror(rc));
        return -1;
    }

    for (ai = res; ai != NULL; ai = ai->ai_next) {
        fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        if (fd < 0)
            continue;
        if (connect(fd, ai->ai_addr, ai->ai_addrlen) == 0)
            break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);

    if (fd < 0) {
        snprintf(errmsg, errmsg_size, "Nu ma pot conecta la %s:%u", host, (unsigned)port);
        return -1;
    }
    net_conn_init(conn, fd);
    return 0;
}

int client_send_hello(net_conn_t *conn, const char *name)
{
    return net_send_line(conn->fd, CMD_HELLO " %s", name);
}

int client_send_play(net_conn_t *conn, int hand_index)
{
    return net_send_line(conn->fd, CMD_PLAY " %d", hand_index);
}

int client_send_draw(net_conn_t *conn)
{
    return net_send_line(conn->fd, CMD_DRAW);
}

int client_send_rematch(net_conn_t *conn)
{
    return net_send_line(conn->fd, CMD_REMATCH);
}

int client_send_quit(net_conn_t *conn)
{
    return net_send_line(conn->fd, CMD_QUIT);
}
