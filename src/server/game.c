#include "server/game.h"
#include "server/server.h"

#include <poll.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define INITIAL_HAND_CARDS 4   /* + 1 Defuse */
#define EXTRA_DEFUSES_2P   2   /* reguli: la 2-3 jucatori se pun 2 Defuse inapoi */

game_t *game_create(int id, player_t *a, player_t *b)
{
    game_t *g = calloc(1, sizeof(*g));

    if (g == NULL)
        return NULL;
    g->id = id;
    g->players[0] = a;
    g->players[1] = b;
    g->seed = (unsigned int)time(NULL) ^ (unsigned int)(id * 2654435761u);
    g->winner = -1;
    return g;
}

void game_destroy(game_t *g)
{
    for (int i = 0; i < GAME_PLAYERS; i++) {
        if (g->players[i]) {
            net_close(&g->players[i]->conn);
            free(g->players[i]);
        }
    }
    free(g);
}

void game_setup(game_t *g)
{
    card_pile_t *deck = &g->deck;

    deck_build_full(deck);

    /* Scoatem Exploding Kittens si Defuse inainte de impartire. */
    while (pile_take_type(deck, CARD_EXPLODING_KITTEN) == 0) {}
    while (pile_take_type(deck, CARD_DEFUSE) == 0) {}
    pile_shuffle(deck, &g->seed);

    for (int i = 0; i < GAME_PLAYERS; i++) {
        card_type_t c;
        pile_clear(&g->hands[i]);
        for (int k = 0; k < INITIAL_HAND_CARDS && pile_pop(deck, &c) == 0; k++)
            pile_push(&g->hands[i], c);
        pile_push(&g->hands[i], CARD_DEFUSE);
    }

    for (int k = 0; k < EXTRA_DEFUSES_2P; k++)
        pile_push(deck, CARD_DEFUSE);
    for (int k = 0; k < GAME_PLAYERS - 1; k++)
        pile_push(deck, CARD_EXPLODING_KITTEN);
    pile_shuffle(deck, &g->seed);

    pile_clear(&g->discard);
    g->current = rand_r(&g->seed) % GAME_PLAYERS;
    g->turns_left = 1;
    g->winner = -1;
    g->status = GAME_RUNNING;
    memset(g->rematch_vote, 0, sizeof(g->rematch_vote));
}

void game_send_state(const game_t *g)
{
    for (int i = 0; i < GAME_PLAYERS; i++) {
        int fd = g->players[i]->conn.fd;
        const card_pile_t *hand = &g->hands[i];
        char buf[EK_MAX_LINE_LEN];
        int off = snprintf(buf, sizeof(buf), MSG_HAND);

        for (int k = 0; k < hand->size && off < (int)sizeof(buf) - 4; k++)
            off += snprintf(buf + off, sizeof(buf) - (size_t)off, " %d", (int)hand->cards[k]);

        net_send_line(fd, "%s", buf);
        net_send_line(fd, MSG_DECK " %d", g->deck.size);
        net_send_line(fd, MSG_OPPCARDS " %d", g->hands[1 - i].size);
        net_send_line(fd, MSG_TURN " %s", g->players[g->current]->name);
    }
}

void game_broadcast_info(const game_t *g, const char *fmt, ...)
{
    char text[EK_MAX_LINE_LEN - 8];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(text, sizeof(text), fmt, ap);
    va_end(ap);

    for (int i = 0; i < GAME_PLAYERS; i++)
        net_send_line(g->players[i]->conn.fd, MSG_INFO " %s", text);
}

/* ------------------------------------------------------------------
 * Logica de joc - STUB-uri pentru milestone-ul urmator
 * ------------------------------------------------------------------ */

int game_play_card(game_t *g, int pidx, int hand_idx)
{
    player_t *p = g->players[pidx];

    if (pidx != g->current) {
        net_send_line(p->conn.fd, MSG_ERROR " Nu este randul tau");
        return -1;
    }
    if (hand_idx < 0 || hand_idx >= g->hands[pidx].size) {
        net_send_line(p->conn.fd, MSG_ERROR " Index de carte invalid");
        return -1;
    }

    /* TODO: logica de joc
     *  - scoate cartea din mana si pune-o in g->discard
     *  - perioada de "Nope" pentru adversar
     *  - aplica efectul: Attack / Skip / Favor / Shuffle / SeeTheFuture / pereche de pisici
     */
    game_broadcast_info(g, "%s vrea sa joace %s (logica neimplementata)", p->name,
                        card_name(g->hands[pidx].cards[hand_idx]));
    return 0;
}

int game_draw_card(game_t *g, int pidx)
{
    player_t *p = g->players[pidx];

    if (pidx != g->current) {
        net_send_line(p->conn.fd, MSG_ERROR " Nu este randul tau");
        return -1;
    }

    /* TODO: logica de joc
     *  - pile_pop din g->deck in mana jucatorului
     *  - Exploding Kitten: Defuse (reinserare in pachet) sau pierdere -> GAME_OVER
     *  - game_next_turn()
     */
    game_broadcast_info(g, "%s vrea sa traga o carte (logica neimplementata)", p->name);
    return 0;
}

void game_next_turn(game_t *g)
{
    /* TODO: tine cont de turns_left (Attack) */
    g->turns_left = 1;
    g->current = 1 - g->current;
}

/* ------------------------------------------------------------------ */

static void game_handle_rematch(game_t *g, int pidx)
{
    g->rematch_vote[pidx] = 1;

    if (g->rematch_vote[0] && g->rematch_vote[1]) {
        game_setup(g);
        game_broadcast_info(g, "Meci nou intre %s si %s!", g->players[0]->name,
                            g->players[1]->name);
        game_send_state(g);
        srv_log("Joc #%d: rematch", g->id);
    } else {
        game_broadcast_info(g, "%s cere un meci nou (REMATCH)", g->players[pidx]->name);
    }
}

void game_handle_command(game_t *g, int pidx, const char *line)
{
    char cmd[16];
    const char *args;
    int fd = g->players[pidx]->conn.fd;

    if (proto_split(line, cmd, sizeof(cmd), &args) != 0)
        return;

    if (strcmp(cmd, CMD_PLAY) == 0) {
        game_play_card(g, pidx, atoi(args));
    } else if (strcmp(cmd, CMD_DRAW) == 0) {
        game_draw_card(g, pidx);
    } else if (strcmp(cmd, CMD_REMATCH) == 0) {
        game_handle_rematch(g, pidx);
    } else if (strcmp(cmd, CMD_QUIT) == 0) {
        srv_log("Joc #%d: %s a parasit jocul", g->id, g->players[pidx]->name);
        net_send_line(g->players[1 - pidx]->conn.fd, MSG_OPPLEFT);
        g->status = GAME_ABORTED;
    } else {
        net_send_line(fd, MSG_ERROR " Comanda necunoscuta: %s", cmd);
    }
}

void *game_thread_main(void *arg)
{
    game_t *g = arg;
    char line[EK_MAX_LINE_LEN];

    for (int i = 0; i < GAME_PLAYERS; i++)
        net_send_line(g->players[i]->conn.fd, MSG_PAIRED " %s", g->players[1 - i]->name);

    game_setup(g);
    game_broadcast_info(g, "Meciul #%d a inceput: %s vs %s", g->id, g->players[0]->name,
                        g->players[1]->name);
    game_send_state(g);

    while (g->status != GAME_ABORTED) {
        struct pollfd pfds[GAME_PLAYERS];

        for (int i = 0; i < GAME_PLAYERS; i++) {
            pfds[i].fd = g->players[i]->conn.fd;
            pfds[i].events = POLLIN;
            pfds[i].revents = 0;
        }
        if (poll(pfds, GAME_PLAYERS, -1) < 0)
            continue;

        for (int i = 0; i < GAME_PLAYERS && g->status != GAME_ABORTED; i++) {
            if (!(pfds[i].revents & (POLLIN | POLLHUP | POLLERR)))
                continue;

            if (net_fill(&g->players[i]->conn) <= 0) {
                srv_log("Joc #%d: %s s-a deconectat", g->id, g->players[i]->name);
                net_send_line(g->players[1 - i]->conn.fd, MSG_OPPLEFT);
                g->status = GAME_ABORTED;
                break;
            }
            while (g->status != GAME_ABORTED &&
                   net_pop_line(&g->players[i]->conn, line, sizeof(line)))
                game_handle_command(g, i, line);
        }
    }

    srv_log("Joc #%d terminat", g->id);
    game_destroy(g);
    return NULL;
}
