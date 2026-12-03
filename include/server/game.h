#ifndef EK_SERVER_GAME_H
#define EK_SERVER_GAME_H

#include "server/deck.h"
#include "server/player.h"

#define GAME_PLAYERS 2

typedef enum {
    GAME_RUNNING,
    GAME_OVER,      /* meci terminat, se poate cere REMATCH */
    GAME_ABORTED    /* un jucator a iesit / s-a deconectat */
} game_status_t;

/* Starea completa a unui meci. Exista doar pe server. */
typedef struct {
    int id;
    player_t *players[GAME_PLAYERS];
    card_pile_t deck;                   /* pachetul de tras */
    card_pile_t discard;                /* cartile jucate */
    card_pile_t hands[GAME_PLAYERS];
    int current;                        /* indexul jucatorului la rand */
    int turns_left;                     /* ture ramase (Attack -> 2) */
    int winner;                         /* -1 daca nu e decis */
    int rematch_vote[GAME_PLAYERS];
    game_status_t status;
    unsigned int seed;
} game_t;

/* Creeaza un joc pentru doi jucatori (preia ownership-ul lor). */
game_t *game_create(int id, player_t *a, player_t *b);

/* Inchide conexiunile si elibereaza memoria. */
void game_destroy(game_t *g);

/* Pregateste un meci nou: pachet, impartire carti, primul jucator. */
void game_setup(game_t *g);

/* Trimite fiecarui jucator starea vizibila lui (mana, pachet, tura). */
void game_send_state(const game_t *g);

/* Trimite un mesaj INFO ambilor jucatori. */
void game_broadcast_info(const game_t *g, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));

/* Proceseaza o linie primita de la jucatorul pidx. */
void game_handle_command(game_t *g, int pidx, const char *line);

/* --- Logica de joc (TODO pentru milestone-urile urmatoare) --- */
int game_play_card(game_t *g, int pidx, int hand_idx);
int game_draw_card(game_t *g, int pidx);
void game_next_turn(game_t *g);

/* Functia de thread: ruleaza un meci (si rematch-urile) pana la final. */
void *game_thread_main(void *arg);

#endif /* EK_SERVER_GAME_H */
