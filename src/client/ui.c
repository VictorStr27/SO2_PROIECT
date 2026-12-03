#include "client/ui.h"

#include <ctype.h>
#include <locale.h>
#include <ncurses.h>
#include <string.h>

int ui_init(void)
{
    setlocale(LC_ALL, "");
    if (initscr() == NULL)
        return -1;
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);
    set_escdelay(25);

    if (has_colors()) {
        start_color();
        use_default_colors();
        init_pair(CP_DEFAULT, -1, -1);
        init_pair(CP_TITLE, COLOR_YELLOW, -1);
        init_pair(CP_HIGHLIGHT, COLOR_BLACK, COLOR_YELLOW);
        init_pair(CP_FOOTER, COLOR_BLACK, COLOR_CYAN);
        init_pair(CP_KITTEN, COLOR_RED, -1);
        init_pair(CP_DEFUSE, COLOR_GREEN, -1);
        init_pair(CP_ACTION, COLOR_CYAN, -1);
        init_pair(CP_NOPE, COLOR_MAGENTA, -1);
        init_pair(CP_CAT, COLOR_YELLOW, -1);
        init_pair(CP_ERROR, COLOR_RED, -1);
        init_pair(CP_SYSTEM, COLOR_BLUE, -1);
    }
    return 0;
}

void ui_shutdown(void)
{
    endwin();
}

int ui_check_size(void)
{
    if (COLS >= UI_MIN_COLS && LINES >= UI_MIN_ROWS)
        return 1;

    erase();
    mvprintw(LINES / 2, 0, "Terminal prea mic (%dx%d). Minim %dx%d.", COLS, LINES, UI_MIN_COLS,
             UI_MIN_ROWS);
    refresh();
    return 0;
}

void ui_box(int y, int x, int h, int w, const char *title)
{
    mvhline(y, x + 1, ACS_HLINE, w - 2);
    mvhline(y + h - 1, x + 1, ACS_HLINE, w - 2);
    mvvline(y + 1, x, ACS_VLINE, h - 2);
    mvvline(y + 1, x + w - 1, ACS_VLINE, h - 2);
    mvaddch(y, x, ACS_ULCORNER);
    mvaddch(y, x + w - 1, ACS_URCORNER);
    mvaddch(y + h - 1, x, ACS_LLCORNER);
    mvaddch(y + h - 1, x + w - 1, ACS_LRCORNER);

    if (title && *title) {
        attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
        mvprintw(y, x + 2, " %.*s ", w - 6, title);
        attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);
    }
}

static void ui_bar(int y, const char *text)
{
    attron(COLOR_PAIR(CP_FOOTER));
    mvhline(y, 0, ' ', COLS);
    mvprintw(y, 1, "%.*s", COLS - 2, text);
    attroff(COLOR_PAIR(CP_FOOTER));
}

void ui_header(const char *text)
{
    attron(A_BOLD);
    ui_bar(0, text);
    attroff(A_BOLD);
}

void ui_footer(const char *text)
{
    ui_bar(LINES - 1, text);
}

void ui_print_clipped(int y, int x, int width, const char *text)
{
    if (width > 0)
        mvprintw(y, x, "%.*s", width, text);
}

int ui_card_attr(card_type_t card)
{
    switch (card) {
    case CARD_EXPLODING_KITTEN:
        return COLOR_PAIR(CP_KITTEN) | A_BOLD;
    case CARD_DEFUSE:
        return COLOR_PAIR(CP_DEFUSE) | A_BOLD;
    case CARD_NOPE:
        return COLOR_PAIR(CP_NOPE);
    case CARD_ATTACK:
    case CARD_SKIP:
    case CARD_FAVOR:
    case CARD_SHUFFLE:
    case CARD_SEE_THE_FUTURE:
        return COLOR_PAIR(CP_ACTION);
    default:
        return COLOR_PAIR(CP_CAT);
    }
}

/* Fereastra modala centrata; intoarce WINDOW-ul creat. */
static WINDOW *modal_open(const char *title, int h, int w)
{
    WINDOW *win;

    if (w > COLS - 2)
        w = COLS - 2;
    win = newwin(h, w, (LINES - h) / 2, (COLS - w) / 2);
    keypad(win, TRUE);
    box(win, 0, 0);
    wattron(win, COLOR_PAIR(CP_TITLE) | A_BOLD);
    mvwprintw(win, 0, 2, " %.*s ", w - 6, title);
    wattroff(win, COLOR_PAIR(CP_TITLE) | A_BOLD);
    return win;
}

static void modal_close(WINDOW *win)
{
    delwin(win);
    touchwin(stdscr);
    refresh();
}

void ui_message(const char *title, const char *msg)
{
    int w = (int)strlen(msg) + 6;
    WINDOW *win;

    if (w < 30)
        w = 30;
    win = modal_open(title, 5, w);
    mvwprintw(win, 1, 2, "%.*s", w - 4, msg);
    wattron(win, A_DIM);
    mvwprintw(win, 3, 2, "Apasa orice tasta...");
    wattroff(win, A_DIM);
    wrefresh(win);
    wgetch(win);
    modal_close(win);
}

int ui_confirm(const char *title, const char *question)
{
    int w = (int)strlen(question) + 6;
    int ch, result = -1;
    WINDOW *win;

    if (w < 30)
        w = 30;
    win = modal_open(title, 5, w);
    mvwprintw(win, 1, 2, "%.*s", w - 4, question);
    mvwprintw(win, 3, 2, "[D]a / [N]u");
    wrefresh(win);

    while (result < 0) {
        ch = wgetch(win);
        if (ch == 'd' || ch == 'D' || ch == 'y' || ch == 'Y')
            result = 1;
        else if (ch == 'n' || ch == 'N' || ch == KEY_ESCAPE)
            result = 0;
    }
    modal_close(win);
    return result;
}

int ui_input(const char *title, const char *prompt, char *buf, size_t size)
{
    char tmp[128];
    size_t len, max = size - 1 < sizeof(tmp) - 1 ? size - 1 : sizeof(tmp) - 1;
    int w = 50, result = -1;
    WINDOW *win;

    snprintf(tmp, sizeof(tmp), "%s", buf);
    len = strlen(tmp);

    win = modal_open(title, 6, w);
    curs_set(1);

    while (result < 0) {
        int ch;

        mvwprintw(win, 1, 2, "%.*s", w - 4, prompt);
        mvwhline(win, 2, 2, ' ', w - 4);
        wattron(win, A_UNDERLINE);
        mvwprintw(win, 2, 2, "%-*.*s", w - 5, w - 5, tmp);
        wattroff(win, A_UNDERLINE);
        wattron(win, A_DIM);
        mvwprintw(win, 4, 2, "Enter = OK, Esc = Anuleaza");
        wattroff(win, A_DIM);
        wmove(win, 2, 2 + (int)len);
        wrefresh(win);

        ch = wgetch(win);
        if (ch == '\n' || ch == KEY_ENTER) {
            result = len > 0;
            if (result)
                snprintf(buf, size, "%s", tmp);
        } else if (ch == KEY_ESCAPE) {
            result = 0;
        } else if ((ch == KEY_BACKSPACE || ch == 127 || ch == 8) && len > 0) {
            tmp[--len] = '\0';
        } else if (ch >= 32 && ch < 127 && isgraph(ch) && len < max) {
            tmp[len++] = (char)ch;
            tmp[len] = '\0';
        }
    }

    curs_set(0);
    modal_close(win);
    return result;
}
