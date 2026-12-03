#include "client/ui_help.h"
#include "client/log.h"
#include "client/ui.h"
#include "common/cards.h"

#include <ncurses.h>
#include <stdio.h>
#include <string.h>

#define HELP_MAX_LINES 1024
#define HELP_LINE_LEN  256

typedef struct {
    char text[HELP_LINE_LEN];
    int attr;
} help_line_t;

static help_line_t lines[HELP_MAX_LINES];
static int nlines;

static const char *TAB_NAMES[HELP_TAB_COUNT] = {"Reguli", "Carti", "Jurnal"};

/* Textul regulilor. Liniile care incep cu '#' sunt titluri. */
static const char *RULES[] = {
    "# Scopul jocului",
    "Ultimul jucator care nu a explodat castiga meciul.",
    "",
    "# Pregatire (2 jucatori)",
    "- Se scot din pachet cartile Exploding Kitten si Defuse.",
    "- Fiecare jucator primeste 4 carti si 1 Defuse.",
    "- Se pun inapoi in pachet 2 Defuse si 1 Exploding Kitten, apoi se amesteca.",
    "",
    "# Desfasurarea turei",
    "- Poti juca oricate carti din mana (sau niciuna).",
    "- Tura se termina cand tragi o carte din pachet.",
    "- Daca tragi un Exploding Kitten si nu ai Defuse, ai pierdut.",
    "- Daca ai Defuse, il joci si pui pisica inapoi in pachet, oriunde vrei, in secret.",
    "",
    "# Carti speciale",
    "- Nope anuleaza orice actiune, chiar si un alt Nope. Se poate juca oricand.",
    "- Doua pisici identice jucate impreuna: furi o carte aleatoare de la adversar.",
    "- Attack: adversarul trebuie sa joace 2 ture la rand.",
    "",
    "# Dupa meci",
    "- Ambii jucatori pot cere un meci nou (R), cu acelasi adversar.",
    "",
    "# Controale",
    "- Lobby: Sus/Jos pentru navigare, Enter pentru selectie.",
    "- Joc: Sus/Jos alege cartea, Enter o joaca, D trage o carte, Q iesire.",
    "- Oriunde: H deschide ajutorul, L deschide jurnalul.",
    "- In acest ecran: Stanga/Dreapta sau Tab schimba tabul, Sus/Jos deruleaza.",
};
#define RULES_COUNT (int)(sizeof(RULES) / sizeof(RULES[0]))

static void add_line(const char *text, int attr)
{
    if (nlines >= HELP_MAX_LINES)
        return;
    snprintf(lines[nlines].text, HELP_LINE_LEN, "%s", text);
    lines[nlines].attr = attr;
    nlines++;
}

/* Adauga text impartit pe mai multe linii la latimea width (word-wrap). */
static void add_wrapped(const char *text, int attr, int width, int indent)
{
    char buf[HELP_LINE_LEN];
    int len = (int)strlen(text);
    int pos = 0, first = 1;

    if (len == 0) {
        add_line("", attr);
        return;
    }
    while (pos < len) {
        int pad = first ? 0 : indent;
        int avail = width - pad;
        int take = len - pos;

        if (avail < 10)
            avail = 10;
        if (take > avail) {
            take = avail;
            /* taiem la ultimul spatiu */
            while (take > 0 && text[pos + take] != ' ')
                take--;
            if (take == 0)
                take = avail;
        }
        snprintf(buf, sizeof(buf), "%*s%.*s", pad, "", take, text + pos);
        add_line(buf, attr);
        pos += take;
        while (pos < len && text[pos] == ' ')
            pos++;
        first = 0;
    }
}

static void build_content(help_tab_t tab, int width)
{
    char buf[HELP_LINE_LEN];

    nlines = 0;
    switch (tab) {
    case HELP_TAB_RULES:
        for (int i = 0; i < RULES_COUNT; i++) {
            if (RULES[i][0] == '#')
                add_line(RULES[i] + 2, COLOR_PAIR(CP_TITLE) | A_BOLD);
            else
                add_wrapped(RULES[i], A_NORMAL, width, 2);
        }
        break;

    case HELP_TAB_CARDS:
        snprintf(buf, sizeof(buf), "Pachetul complet are %d de carti:", DECK_TOTAL_CARDS);
        add_line(buf, A_BOLD);
        add_line("", A_NORMAL);
        for (int t = 0; t < CARD_TYPE_COUNT; t++) {
            snprintf(buf, sizeof(buf), "%dx %s", card_count_in_deck((card_type_t)t),
                     card_name((card_type_t)t));
            add_line(buf, ui_card_attr((card_type_t)t));
            snprintf(buf, sizeof(buf), "    %s", card_description((card_type_t)t));
            add_wrapped(buf, A_NORMAL, width, 4);
        }
        break;

    case HELP_TAB_LOG:
        if (log_count() == 0)
            add_line("(jurnalul este gol)", A_DIM);
        for (int i = 0; i < log_count(); i++) {
            log_level_t level;
            const char *text = log_get(i, &level);
            int attr = level == LOG_ERROR ? COLOR_PAIR(CP_ERROR)
                     : level == LOG_SYSTEM ? COLOR_PAIR(CP_SYSTEM)
                     : A_NORMAL;
            add_wrapped(text, attr, width, 11);
        }
        break;

    case HELP_TAB_COUNT:
        break;
    }
}

static void draw_help(help_tab_t tab, int scroll)
{
    int box_h = LINES - 2;
    int rows = box_h - 4;
    int x = 2;

    erase();
    ui_header("Exploding Kittens - Ajutor / Jurnal");
    ui_box(1, 0, box_h, COLS, NULL);

    /* taburile */
    move(2, x);
    for (int t = 0; t < HELP_TAB_COUNT; t++) {
        if (t == (int)tab) {
            attron(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
            printw(" %s ", TAB_NAMES[t]);
            attroff(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
        } else {
            printw(" %s ", TAB_NAMES[t]);
        }
        printw("  ");
    }
    mvhline(3, 1, ACS_HLINE, COLS - 2);

    for (int i = 0; i < rows && scroll + i < nlines; i++) {
        attron(lines[scroll + i].attr);
        ui_print_clipped(4 + i, x, COLS - 4, lines[scroll + i].text);
        attroff(lines[scroll + i].attr);
    }

    if (nlines > rows) {
        attron(A_DIM);
        mvprintw(1, COLS - 20, " %d-%d / %d ", scroll + 1,
                 scroll + rows < nlines ? scroll + rows : nlines, nlines);
        attroff(A_DIM);
    }

    ui_footer("Stanga/Dreapta/Tab Tab | Sus/Jos/PgUp/PgDn Derulare | Q / Esc Inapoi");
    refresh();
}

void ui_help_run(help_tab_t start_tab)
{
    help_tab_t tab = start_tab;
    int scroll = 0;
    int jump_to_end = (tab == HELP_TAB_LOG);

    nodelay(stdscr, FALSE);
    for (;;) {
        int rows = LINES - 6;
        int max_scroll;
        int ch;

        build_content(tab, COLS - 4);
        max_scroll = nlines > rows ? nlines - rows : 0;
        if (jump_to_end) {
            scroll = max_scroll;
            jump_to_end = 0;
        }
        if (scroll > max_scroll)
            scroll = max_scroll;
        if (scroll < 0)
            scroll = 0;

        if (ui_check_size())
            draw_help(tab, scroll);

        ch = getch();
        switch (ch) {
        case KEY_LEFT:
            tab = (help_tab_t)((tab + HELP_TAB_COUNT - 1) % HELP_TAB_COUNT);
            scroll = 0;
            jump_to_end = (tab == HELP_TAB_LOG);
            break;
        case KEY_RIGHT:
        case '\t':
            tab = (help_tab_t)((tab + 1) % HELP_TAB_COUNT);
            scroll = 0;
            jump_to_end = (tab == HELP_TAB_LOG);
            break;
        case KEY_UP:
        case 'k':
            scroll--;
            break;
        case KEY_DOWN:
        case 'j':
            scroll++;
            break;
        case KEY_PPAGE:
            scroll -= rows;
            break;
        case KEY_NPAGE:
        case ' ':
            scroll += rows;
            break;
        case KEY_HOME:
            scroll = 0;
            break;
        case KEY_END:
            scroll = max_scroll;
            break;
        case 'q':
        case 'Q':
        case KEY_ESCAPE:
        case 'h':
        case 'H':
            return;
        default:
            break;
        }
    }
}
