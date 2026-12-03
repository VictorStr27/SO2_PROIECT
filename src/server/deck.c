#include "server/deck.h"

#include <stdlib.h>

void pile_clear(card_pile_t *pile)
{
    pile->size = 0;
}

int pile_push(card_pile_t *pile, card_type_t card)
{
    if (pile->size >= DECK_TOTAL_CARDS)
        return -1;
    pile->cards[pile->size++] = card;
    return 0;
}

int pile_pop(card_pile_t *pile, card_type_t *out)
{
    if (pile->size == 0)
        return -1;
    *out = pile->cards[--pile->size];
    return 0;
}

int pile_insert_at(card_pile_t *pile, int pos, card_type_t card)
{
    if (pile->size >= DECK_TOTAL_CARDS || pos < 0 || pos > pile->size)
        return -1;
    for (int i = pile->size; i > pos; i--)
        pile->cards[i] = pile->cards[i - 1];
    pile->cards[pos] = card;
    pile->size++;
    return 0;
}

int pile_remove_at(card_pile_t *pile, int idx, card_type_t *out)
{
    if (idx < 0 || idx >= pile->size)
        return -1;
    if (out)
        *out = pile->cards[idx];
    for (int i = idx; i < pile->size - 1; i++)
        pile->cards[i] = pile->cards[i + 1];
    pile->size--;
    return 0;
}

int pile_take_type(card_pile_t *pile, card_type_t type)
{
    for (int i = 0; i < pile->size; i++) {
        if (pile->cards[i] == type)
            return pile_remove_at(pile, i, NULL);
    }
    return -1;
}

void pile_shuffle(card_pile_t *pile, unsigned int *seed)
{
    for (int i = pile->size - 1; i > 0; i--) {
        int j = rand_r(seed) % (i + 1);
        card_type_t tmp = pile->cards[i];
        pile->cards[i] = pile->cards[j];
        pile->cards[j] = tmp;
    }
}

void deck_build_full(card_pile_t *deck)
{
    pile_clear(deck);
    for (int t = 0; t < CARD_TYPE_COUNT; t++) {
        for (int k = 0; k < card_count_in_deck((card_type_t)t); k++)
            pile_push(deck, (card_type_t)t);
    }
}
