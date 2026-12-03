#include "common/net.h"
#include "common/protocol.h"

#include <errno.h>
#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

/* MSG_NOSIGNAL nu exista pe macOS; acolo SIGPIPE e ignorat oricum in main(). */
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

void net_conn_init(net_conn_t *conn, int fd)
{
    conn->fd = fd;
    conn->len = 0;
}

void net_close(net_conn_t *conn)
{
    if (conn->fd >= 0) {
        close(conn->fd);
        conn->fd = -1;
    }
    conn->len = 0;
}

int net_send_line(int fd, const char *fmt, ...)
{
    char line[EK_MAX_LINE_LEN + 1];
    va_list ap;
    int n;
    size_t sent = 0;

    va_start(ap, fmt);
    n = vsnprintf(line, sizeof(line) - 1, fmt, ap);
    va_end(ap);
    if (n < 0)
        return -1;
    if ((size_t)n > sizeof(line) - 2)
        n = (int)sizeof(line) - 2;
    line[n++] = '\n';

    while (sent < (size_t)n) {
        /* MSG_NOSIGNAL: nu primim SIGPIPE daca peer-ul a inchis conexiunea */
        ssize_t w = send(fd, line + sent, (size_t)n - sent, MSG_NOSIGNAL);
        if (w < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        sent += (size_t)w;
    }
    return 0;
}

int net_fill(net_conn_t *conn)
{
    ssize_t r;

    if (conn->len >= sizeof(conn->buf)) {
        /* linie prea lunga fara '\n' -> o aruncam */
        conn->len = 0;
    }
    do {
        r = recv(conn->fd, conn->buf + conn->len, sizeof(conn->buf) - conn->len, 0);
    } while (r < 0 && errno == EINTR);

    if (r > 0)
        conn->len += (size_t)r;
    return (int)r;
}

int net_pop_line(net_conn_t *conn, char *out, size_t out_size)
{
    char *nl = memchr(conn->buf, '\n', conn->len);
    size_t line_len, copy_len;

    if (nl == NULL)
        return 0;

    line_len = (size_t)(nl - conn->buf);
    copy_len = line_len < out_size - 1 ? line_len : out_size - 1;
    memcpy(out, conn->buf, copy_len);
    out[copy_len] = '\0';
    if (copy_len > 0 && out[copy_len - 1] == '\r')
        out[copy_len - 1] = '\0';

    conn->len -= line_len + 1;
    memmove(conn->buf, nl + 1, conn->len);
    return 1;
}

int net_read_line(net_conn_t *conn, char *out, size_t out_size)
{
    while (!net_pop_line(conn, out, out_size)) {
        int r = net_fill(conn);
        if (r <= 0)
            return r;
    }
    return 1;
}

int net_is_alive(int fd)
{
    struct pollfd pfd = {.fd = fd, .events = POLLIN};
    char c;

    if (poll(&pfd, 1, 0) <= 0)
        return 1; /* nimic de citit -> inca conectat */
    if (pfd.revents & (POLLHUP | POLLERR | POLLNVAL))
        return 0;
    /* date disponibile: verificam daca e EOF */
    return recv(fd, &c, 1, MSG_PEEK | MSG_DONTWAIT) != 0;
}
