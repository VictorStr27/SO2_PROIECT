#include "server/matchmaking.h"
#include "server/game.h"
#include "server/server.h"

#include <pthread.h>
#include <stdlib.h>

static pthread_mutex_t mm_mutex = PTHREAD_MUTEX_INITIALIZER;
static player_t *waiting_player = NULL;
static int next_game_id = 0;

void matchmaking_add(player_t *p)
{
    player_t *opponent;
    game_t *game;
    pthread_t tid;
    int id;

    pthread_mutex_lock(&mm_mutex);

    /* Jucatorul care astepta s-ar putea sa se fi deconectat intre timp. */
    if (waiting_player != NULL && !net_is_alive(waiting_player->conn.fd)) {
        srv_log("%s s-a deconectat in timp ce astepta", waiting_player->name);
        net_close(&waiting_player->conn);
        free(waiting_player);
        waiting_player = NULL;
    }

    if (waiting_player == NULL) {
        waiting_player = p;
        /* trimis sub mutex, ca WAIT sa ajunga sigur inainte de PAIRED */
        net_send_line(p->conn.fd, MSG_WAIT);
        pthread_mutex_unlock(&mm_mutex);
        srv_log("%s asteapta un adversar", p->name);
        return;
    }

    opponent = waiting_player;
    waiting_player = NULL;
    id = ++next_game_id;
    pthread_mutex_unlock(&mm_mutex);

    game = game_create(id, opponent, p);
    if (game == NULL) {
        net_close(&opponent->conn);
        net_close(&p->conn);
        free(opponent);
        free(p);
        return;
    }

    if (pthread_create(&tid, NULL, game_thread_main, game) != 0) {
        game_destroy(game);
        return;
    }
    pthread_detach(tid);
    srv_log("Joc #%d pornit: %s vs %s", id, opponent->name, p->name);
}
