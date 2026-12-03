#ifndef EK_CLIENT_GAME_VIEW_H
#define EK_CLIENT_GAME_VIEW_H

#include "common/cards.h"
#include "common/protocol.h"

/*
 * Ce vede clientul din joc. Este completat EXCLUSIV din mesajele
 * primite de la server; clientul nu calculeaza nimic din reguli.
 */
typedef struct {
    char my_name[EK_MAX_NAME_LEN + 1];
    char opp_name[EK_MAX_NAME_LEN + 1];
    char turn_name[EK_MAX_NAME_LEN + 1];
    char winner[EK_MAX_NAME_LEN + 1];
    card_type_t hand[EK_MAX_HAND];
    int hand_size;
    int opp_hand_size;
    int deck_size;
    int selected;       /* cartea selectata in UI */
    int game_over;
} game_view_t;

/* Evenimente rezultate din procesarea unui mesaj de la server. */
typedef enum {
    VIEW_EV_NONE,
    VIEW_EV_WELCOME,
    VIEW_EV_WAIT,
    VIEW_EV_PAIRED,
    VIEW_EV_ERROR,
    VIEW_EV_OPPLEFT,
    VIEW_EV_GAMEOVER,
    VIEW_EV_UNKNOWN
} view_event_t;

void game_view_init(game_view_t *v, const char *my_name);

/* Aplica un mesaj de la server asupra starii vizuale (si il pune in jurnal). */
view_event_t game_view_apply(game_view_t *v, const char *line);

int game_view_is_my_turn(const game_view_t *v);

#endif /* EK_CLIENT_GAME_VIEW_H */
