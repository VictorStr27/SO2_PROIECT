#include "client/ui_game.h"
#include "client/client_net.h"
#include "client/log.h"
#include "client/ui.h"
#include "client/ui_help.h"

#include <ncurses.h>
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define TABLE_H  7
#define DETAIL_H 4

static void draw_table(const game_view_t *v, int y, int x, int w)
{
    int max_backs = (w - 6) / 4;

    ui_box(y, x, TABLE_H, w, "Masa de joc");

    mvprintw(y + 1, x + 2, "Adversar: ");
    attron(A_BOLD);
    printw("%-*.*s", 16, 16, v->opp_name);
    attroff(A_BOLD);
    printw("  Carti in mana: %d", v->opp_hand_size);

    move(y + 2, x + 2);
    for (int i = 0; i < v->opp_hand_size && i < max_backs; i++)
        printw("[?] ");

    mvprintw(y + 3, x + 2, "Pachet:   ");
    attron(A_BOLD);
    printw("%d", v->deck_size);
    attroff(A_BOLD);
    printw(" carti");

    if (v->game_over) {
        attron(COLOR_PAIR(CP_KITTEN) | A_BOLD);
        mvprintw(y + 5, x + 2, "MECI TERMINAT - castigator: %.*s  (R = meci nou)", w - 40,
                 v->winner);
        attroff(COLOR_PAIR(CP_KITTEN) | A_BOLD);
    } else if (game_view_is_my_turn(v)) {
        attron(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
        mvprintw(y + 5, x + 2, " ESTE RANDUL TAU ");
        attroff(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
    } else if (v->turn_name[0]) {
        attron(A_DIM);
        mvprintw(y + 5, x + 2, "Este randul lui %.*s", w - 22, v->turn_name);
        attroff(A_DIM);
    }
}

static void draw_hand(const game_view_t *v, int y, int x, int h, int w)
{
    char title[48];
    int rows = h - 2;
    int first = 0;

    snprintf(title, sizeof(title), "Mana ta (%d carti)", v->hand_size);
    ui_box(y, x, h, w, title);

    if (v->hand_size == 0) {
        attron(A_DIM);
        mvprintw(y + 1, x + 2, "(nicio carte)");
        attroff(A_DIM);
        return;
    }

    /* derulare: cartea selectata ramane vizibila */
    if (v->selected >= rows)
        first = v->selected - rows + 1;

    for (int i = first; i < v->hand_size && i - first < rows; i++) {
        int row = y + 1 + (i - first);
        card_type_t c = v->hand[i];

        if (i == v->selected) {
            attron(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
            mvprintw(row, x + 1, " > %2d. %-*.*s", i + 1, w - 10, w - 10, card_name(c));
            attroff(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
        } else {
            mvprintw(row, x + 1, "   %2d. ", i + 1);
            attron(ui_card_attr(c));
            printw("%-*.*s", w - 10, w - 10, card_name(c));
            attroff(ui_card_attr(c));
        }
    }
}

static void draw_detail(const game_view_t *v, int y, int x, int w)
{
    ui_box(y, x, DETAIL_H, w, "Carte selectata");
    if (v->hand_size == 0)
        return;

    card_type_t c = v->hand[v->selected];
    attron(ui_card_attr(c));
    ui_print_clipped(y + 1, x + 2, w - 4, card_name(c));
    attroff(ui_card_attr(c));
    ui_print_clipped(y + 2, x + 2, w - 4, card_description(c));
}

static void draw_log(int y, int x, int h, int w)
{
    int rows = h - 2;
    int n = log_count();
    int first = n > rows ? n - rows : 0;

    ui_box(y, x, h, w, "Jurnal");
    for (int i = first; i < n; i++) {
        log_level_t level;
        const char *text = log_get(i, &level);
        int attr = level == LOG_ERROR ? COLOR_PAIR(CP_ERROR)
                 : level == LOG_SYSTEM ? COLOR_PAIR(CP_SYSTEM)
                 : A_NORMAL;

        attron(attr);
        /* sarim peste timestamp ("[HH:MM:SS] ") ca sa incapa mai mult text */
        ui_print_clipped(y + 1 + (i - first), x + 2, w - 4, strlen(text) > 11 ? text + 11 : text);
        attroff(attr);
    }
}

static void draw_game(const game_view_t *v)
{
    char header[128];
    int left_w = COLS * 58 / 100;
    int right_w = COLS - left_w;
    int hand_y = 1 + TABLE_H;
    int hand_h = LINES - 1 - hand_y - DETAIL_H;

    erase();
    snprintf(header, sizeof(header), "Exploding Kittens - %s vs %s", v->my_name, v->opp_name);
    ui_header(header);

    draw_table(v, 1, 0, left_w);
    draw_hand(v, hand_y, 0, hand_h, left_w);
    draw_detail(v, hand_y + hand_h, 0, left_w);
    draw_log(1, left_w, LINES - 2, right_w);

    ui_footer("Sus/Jos Carte | Enter Joaca | D Trage | R Meci nou | H Ajutor | L Jurnal | Q Iesire");
    refresh();
}

/* Returneaza 1 daca jucatorul a ales sa iasa. */
static int handle_key(net_conn_t *conn, game_view_t *v, int ch)
{
    switch (ch) {
    case KEY_UP:
    case 'k':
        if (v->selected > 0)
            v->selected--;
        break;
    case KEY_DOWN:
    case 'j':
        if (v->selected < v->hand_size - 1)
            v->selected++;
        break;
    case '\n':
    case KEY_ENTER:
        if (v->hand_size > 0) {
            log_add(LOG_INFO, "Tu: joci %s", card_name(v->hand[v->selected]));
            client_send_play(conn, v->selected);
        }
        break;
    case 'd':
    case 'D':
        log_add(LOG_INFO, "Tu: tragi o carte");
        client_send_draw(conn);
        break;
    case 'r':
    case 'R':
        log_add(LOG_INFO, "Tu: ceri un meci nou");
        client_send_rematch(conn);
        break;
    case 'h':
    case 'H':
    case KEY_F(1):
        ui_help_run(HELP_TAB_RULES);
        break;
    case 'l':
    case 'L':
        ui_help_run(HELP_TAB_LOG);
        break;
    case 'q':
    case 'Q':
        if (ui_confirm("Iesire", "Sigur vrei sa parasesti meciul?")) {
            client_send_quit(conn);
            return 1;
        }
        break;
    default:
        break;
    }
    return 0;
}

game_exit_t ui_game_run(net_conn_t *conn, game_view_t *v)
{
    char line[EK_MAX_LINE_LEN];

    for (;;) {
        struct pollfd pfds[2] = {
            {.fd = conn->fd, .events = POLLIN},
            {.fd = STDIN_FILENO, .events = POLLIN},
        };
        int ch;

        /* 1. procesam mesajele deja primite */
        while (net_pop_line(conn, line, sizeof(line))) {
            view_event_t ev = game_view_apply(v, line);
            if (ev == VIEW_EV_OPPLEFT) {
                ui_message("Meci incheiat", "Adversarul a parasit jocul.");
                return GAME_EXIT_OPPLEFT;
            }
        }

        /* 2. desenam */
        if (ui_check_size())
            draw_game(v);

        /* 3. asteptam retea sau tastatura */
        if (poll(pfds, 2, 200) < 0)
            pfds[0].revents = 0;

        if (pfds[0].revents & (POLLIN | POLLHUP | POLLERR)) {
            if (net_fill(conn) <= 0) {
                log_add(LOG_ERROR, "Conexiunea cu serverul s-a pierdut");
                ui_message("Eroare", "Conexiunea cu serverul s-a pierdut.");
                return GAME_EXIT_DISCONNECTED;
            }
        }

        nodelay(stdscr, TRUE);
        while ((ch = getch()) != ERR) {
            nodelay(stdscr, FALSE);
            if (handle_key(conn, v, ch))
                return GAME_EXIT_QUIT;
            nodelay(stdscr, TRUE);
        }
        nodelay(stdscr, FALSE);
    }
}
