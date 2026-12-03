#ifndef EK_SERVER_DECK_H
#define EK_SERVER_DECK_H

#include "common/cards.h"

/*
 * Un "teanc" de carti: folosit pentru pachetul de tras, pentru teancul
 * de carti jucate si pentru mana fiecarui jucator.
 * Varful pachetului este ultimul element (cards[size - 1]).
 */
typedef struct {
    card_type_t cards[DECK_TOTAL_CARDS];
    int size;
} card_pile_t;

void pile_clear(card_pile_t *pile);

/* Adauga o carte deasupra. Returneaza 0 / -1 daca teancul e plin. */
int pile_push(card_pile_t *pile, card_type_t card);

/* Scoate cartea de deasupra in *out. Returneaza 0 / -1 daca e gol. */
int pile_pop(card_pile_t *pile, card_type_t *out);

/* Insereaza o carte la pozitia pos (0 = fundul pachetului). */
int pile_insert_at(card_pile_t *pile, int pos, card_type_t card);

/* Scoate cartea de la pozitia idx. */
int pile_remove_at(card_pile_t *pile, int idx, card_type_t *out);

/* Scoate prima carte de tipul dat. Returneaza 0 / -1 daca nu exista. */
int pile_take_type(card_pile_t *pile, card_type_t type);

/* Amesteca teancul (Fisher-Yates). seed este starea generatorului. */
void pile_shuffle(card_pile_t *pile, unsigned int *seed);

/* Construieste pachetul complet de 56 de carti (neamestecat). */
void deck_build_full(card_pile_t *deck);

#endif /* EK_SERVER_DECK_H */
