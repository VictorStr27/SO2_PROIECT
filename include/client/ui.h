#ifndef EK_CLIENT_UI_H
#define EK_CLIENT_UI_H

#include <stddef.h>

#include "common/cards.h"

/* Dimensiunea minima a terminalului. */
#define UI_MIN_COLS 80
#define UI_MIN_ROWS 24

#define KEY_ESCAPE 27

/* Perechi de culori ncurses. */
enum {
    CP_DEFAULT = 1,
    CP_TITLE,
    CP_HIGHLIGHT,
    CP_FOOTER,
    CP_KITTEN,
    CP_DEFUSE,
    CP_ACTION,
    CP_NOPE,
    CP_CAT,
    CP_ERROR,
    CP_SYSTEM
};

/* Initializare / inchidere ncurses. */
int ui_init(void);
void ui_shutdown(void);

/* 1 daca terminalul e suficient de mare; altfel afiseaza un mesaj si intoarce 0. */
int ui_check_size(void);

/* Chenar cu titlu, desenat pe stdscr. */
void ui_box(int y, int x, int h, int w, const char *title);

/* Bara de sus / jos. */
void ui_header(const char *text);
void ui_footer(const char *text);

/* Text taiat la latimea data. */
void ui_print_clipped(int y, int x, int width, const char *text);

/* Atributul de culoare pentru o carte. */
int ui_card_attr(card_type_t card);

/* Ferestre modale. */
void ui_message(const char *title, const char *msg);
int ui_confirm(const char *title, const char *question);
int ui_input(const char *title, const char *prompt, char *buf, size_t size);

#endif /* EK_CLIENT_UI_H */
