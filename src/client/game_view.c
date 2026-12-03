#include "client/game_view.h"
#include "client/log.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void game_view_init(game_view_t *v, const char *my_name)
{
    memset(v, 0, sizeof(*v));
    snprintf(v->my_name, sizeof(v->my_name), "%s", my_name);
}

static void parse_hand(game_view_t *v, const char *args)
{
    char *end;

    v->hand_size = 0;
    while (*args && v->hand_size < EK_MAX_HAND) {
        long c = strtol(args, &end, 10);
        if (end == args)
            break;
        if (card_is_valid((int)c))
            v->hand[v->hand_size++] = (card_type_t)c;
        args = end;
    }
    if (v->selected >= v->hand_size)
        v->selected = v->hand_size > 0 ? v->hand_size - 1 : 0;
}

view_event_t game_view_apply(game_view_t *v, const char *line)
{
    char cmd[16];
    const char *args;

    if (proto_split(line, cmd, sizeof(cmd), &args) != 0)
        return VIEW_EV_NONE;

    if (strcmp(cmd, MSG_WELCOME) == 0) {
        log_add(LOG_SYSTEM, "Conectat ca %s", args);
        return VIEW_EV_WELCOME;
    }
    if (strcmp(cmd, MSG_WAIT) == 0) {
        log_add(LOG_SYSTEM, "Se asteapta un adversar...");
        return VIEW_EV_WAIT;
    }
    if (strcmp(cmd, MSG_PAIRED) == 0) {
        snprintf(v->opp_name, sizeof(v->opp_name), "%s", args);
        log_add(LOG_SYSTEM, "Adversar gasit: %s", args);
        return VIEW_EV_PAIRED;
    }
    if (strcmp(cmd, MSG_HAND) == 0) {
        parse_hand(v, args);
        v->game_over = 0;
        return VIEW_EV_NONE;
    }
    if (strcmp(cmd, MSG_DECK) == 0) {
        v->deck_size = atoi(args);
        return VIEW_EV_NONE;
    }
    if (strcmp(cmd, MSG_OPPCARDS) == 0) {
        v->opp_hand_size = atoi(args);
        return VIEW_EV_NONE;
    }
    if (strcmp(cmd, MSG_TURN) == 0) {
        snprintf(v->turn_name, sizeof(v->turn_name), "%s", args);
        return VIEW_EV_NONE;
    }
    if (strcmp(cmd, MSG_INFO) == 0) {
        log_add(LOG_INFO, "%s", args);
        return VIEW_EV_NONE;
    }
    if (strcmp(cmd, MSG_ERROR) == 0) {
        log_add(LOG_ERROR, "Eroare: %s", args);
        return VIEW_EV_ERROR;
    }
    if (strcmp(cmd, MSG_OPPLEFT) == 0) {
        log_add(LOG_SYSTEM, "Adversarul a parasit jocul");
        return VIEW_EV_OPPLEFT;
    }
    if (strcmp(cmd, MSG_GAMEOVER) == 0) {
        snprintf(v->winner, sizeof(v->winner), "%s", args);
        v->game_over = 1;
        log_add(LOG_SYSTEM, "Meci terminat! Castigator: %s", args);
        return VIEW_EV_GAMEOVER;
    }

    log_add(LOG_ERROR, "Mesaj necunoscut de la server: %s", line);
    return VIEW_EV_UNKNOWN;
}

int game_view_is_my_turn(const game_view_t *v)
{
    return v->turn_name[0] != '\0' && strcmp(v->turn_name, v->my_name) == 0;
}
