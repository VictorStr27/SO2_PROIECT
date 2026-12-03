#ifndef EK_CLIENT_UI_GAME_H
#define EK_CLIENT_UI_GAME_H

#include "client/game_view.h"
#include "common/net.h"

typedef enum {
    GAME_EXIT_QUIT,         /* jucatorul a iesit */
    GAME_EXIT_OPPLEFT,      /* adversarul a plecat */
    GAME_EXIT_DISCONNECTED  /* conexiunea cu serverul s-a pierdut */
} game_exit_t;

/* Meniul / tabla de joc. Ruleaza pana la iesirea din meci. */
game_exit_t ui_game_run(net_conn_t *conn, game_view_t *view);

#endif /* EK_CLIENT_UI_GAME_H */
