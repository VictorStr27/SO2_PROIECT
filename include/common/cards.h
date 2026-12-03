#ifndef EK_COMMON_CARDS_H
#define EK_COMMON_CARDS_H

/*
 * Tipurile de carti din Exploding Kittens (First Edition).
 * Valorile numerice sunt folosite si in protocolul de retea,
 * deci NU schimbati ordinea fara sa actualizati si clientul si serverul.
 */
typedef enum {
    CARD_EXPLODING_KITTEN = 0,
    CARD_DEFUSE,
    CARD_ATTACK,
    CARD_SKIP,
    CARD_FAVOR,
    CARD_SHUFFLE,
    CARD_SEE_THE_FUTURE,
    CARD_NOPE,
    CARD_TACOCAT,
    CARD_CATTERMELON,
    CARD_POTATO,
    CARD_BEARD,
    CARD_RAINBOW,
    CARD_TYPE_COUNT
} card_type_t;

/* Numarul total de carti din pachetul complet (56). */
#define DECK_TOTAL_CARDS 56

/* Numele afisabil al cartii (ex. "Defuse"). */
const char *card_name(card_type_t type);

/* Descriere scurta a efectului cartii (pentru ecranul de help). */
const char *card_description(card_type_t type);

/* Cate carti de acest tip exista in pachetul complet. */
int card_count_in_deck(card_type_t type);

/* 1 daca este o carte "pisica" fara efect propriu (se joaca in perechi). */
int card_is_cat(card_type_t type);

/* 1 daca valoarea primita (ex. din retea) este un tip de carte valid. */
int card_is_valid(int value);

#endif /* EK_COMMON_CARDS_H */
