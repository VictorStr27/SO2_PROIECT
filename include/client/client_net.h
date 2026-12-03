#ifndef EK_CLIENT_CLIENT_NET_H
#define EK_CLIENT_CLIENT_NET_H

#include <stdint.h>

#include "common/net.h"

/* Se conecteaza la server. Returneaza 0 / -1 (errmsg completat). */
int client_connect(const char *host, uint16_t port, net_conn_t *conn,
                   char *errmsg, size_t errmsg_size);

/* Trimite HELLO <nume>. */
int client_send_hello(net_conn_t *conn, const char *name);

/* Comenzi de joc trimise la server. Clientul NU aplica nicio regula. */
int client_send_play(net_conn_t *conn, int hand_index);
int client_send_draw(net_conn_t *conn);
int client_send_rematch(net_conn_t *conn);
int client_send_quit(net_conn_t *conn);

#endif /* EK_CLIENT_CLIENT_NET_H */
