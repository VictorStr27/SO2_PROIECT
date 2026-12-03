#include "common/cards.h"

typedef struct {
    const char *name;
    const char *description;
    int count;
} card_info_t;

static const card_info_t CARD_INFO[CARD_TYPE_COUNT] = {
    [CARD_EXPLODING_KITTEN] = {"Exploding Kitten",
                               "Daca o tragi si nu ai Defuse, ai pierdut.", 4},
    [CARD_DEFUSE]           = {"Defuse",
                               "Dezamorseaza un Exploding Kitten; il pui inapoi in pachet.", 6},
    [CARD_ATTACK]           = {"Attack (2x)",
                               "Termini tura fara sa tragi; adversarul joaca 2 ture.", 4},
    [CARD_SKIP]             = {"Skip",
                               "Termini tura fara sa tragi o carte.", 4},
    [CARD_FAVOR]            = {"Favor",
                               "Adversarul iti da o carte la alegerea lui.", 4},
    [CARD_SHUFFLE]          = {"Shuffle",
                               "Amesteca pachetul de tras.", 4},
    [CARD_SEE_THE_FUTURE]   = {"See The Future (3x)",
                               "Vezi primele 3 carti din pachet.", 5},
    [CARD_NOPE]             = {"Nope",
                               "Anuleaza orice actiune (mai putin Exploding Kitten / Defuse).", 5},
    [CARD_TACOCAT]          = {"Tacocat",
                               "Pisica: o pereche iti permite sa furi o carte aleatoare.", 4},
    [CARD_CATTERMELON]      = {"Cattermelon",
                               "Pisica: o pereche iti permite sa furi o carte aleatoare.", 4},
    [CARD_POTATO]           = {"Hairy Potato Cat",
                               "Pisica: o pereche iti permite sa furi o carte aleatoare.", 4},
    [CARD_BEARD]            = {"Beard Cat",
                               "Pisica: o pereche iti permite sa furi o carte aleatoare.", 4},
    [CARD_RAINBOW]          = {"Rainbow-Ralphing Cat",
                               "Pisica: o pereche iti permite sa furi o carte aleatoare.", 4},
};

int card_is_valid(int value)
{
    return value >= 0 && value < CARD_TYPE_COUNT;
}

const char *card_name(card_type_t type)
{
    return card_is_valid((int)type) ? CARD_INFO[type].name : "???";
}

const char *card_description(card_type_t type)
{
    return card_is_valid((int)type) ? CARD_INFO[type].description : "";
}

int card_count_in_deck(card_type_t type)
{
    return card_is_valid((int)type) ? CARD_INFO[type].count : 0;
}

int card_is_cat(card_type_t type)
{
    return type >= CARD_TACOCAT && type <= CARD_RAINBOW;
}
