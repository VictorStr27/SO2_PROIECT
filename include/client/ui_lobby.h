#ifndef EK_CLIENT_UI_LOBBY_H
#define EK_CLIENT_UI_LOBBY_H

#include "client/client.h"
#include "client/game_view.h"
#include "common/net.h"

typedef enum {
    LOBBY_PLAY,
    LOBBY_QUIT
} lobby_result_t;

typedef enum {
    WAIT_PAIRED,
    WAIT_CANCELLED,
    WAIT_ERROR
} wait_result_t;

/* Meniul de lobby: nume, server, joaca, ajutor, iesire. */
lobby_result_t ui_lobby_run(client_config_t *cfg);

/* Ecranul de asteptare pana serverul asigneaza un adversar. */
wait_result_t ui_lobby_wait(net_conn_t *conn, game_view_t *view);

#endif /* EK_CLIENT_UI_LOBBY_H */
