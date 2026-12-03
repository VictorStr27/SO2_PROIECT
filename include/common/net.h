#ifndef EK_COMMON_NET_H
#define EK_COMMON_NET_H

#include <stddef.h>

#define NET_BUF_SIZE 4096

/* O conexiune TCP cu buffer de receptie pentru citirea pe linii. */
typedef struct {
    int fd;
    char buf[NET_BUF_SIZE];
    size_t len;
} net_conn_t;

void net_conn_init(net_conn_t *conn, int fd);
void net_close(net_conn_t *conn);

/* Trimite o linie formatata (printf-style); '\n' se adauga automat.
 * Returneaza 0 la succes, -1 la eroare. */
int net_send_line(int fd, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

/* Citeste o singura data din socket in buffer.
 * Returneaza nr. de octeti cititi, 0 la EOF, -1 la eroare. */
int net_fill(net_conn_t *conn);

/* Extrage o linie completa din buffer (fara '\n').
 * Returneaza 1 daca s-a extras o linie, 0 daca nu exista inca. */
int net_pop_line(net_conn_t *conn, char *out, size_t out_size);

/* Citeste blocant pana la o linie completa.
 * Returneaza 1 = linie, 0 = conexiune inchisa, -1 = eroare. */
int net_read_line(net_conn_t *conn, char *out, size_t out_size);

/* 1 daca peer-ul pare inca conectat (verificare non-blocanta). */
int net_is_alive(int fd);

#endif /* EK_COMMON_NET_H */
