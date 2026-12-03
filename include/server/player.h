#ifndef EK_SERVER_PLAYER_H
#define EK_SERVER_PLAYER_H

#include "common/net.h"
#include "common/protocol.h"

/* Un jucator conectat la server, identificat prin nume. */
typedef struct {
    net_conn_t conn;
    char name[EK_MAX_NAME_LEN + 1];
} player_t;

#endif /* EK_SERVER_PLAYER_H */
