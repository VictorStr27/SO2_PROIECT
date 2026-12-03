#include "client/ui_lobby.h"
#include "client/log.h"
#include "client/ui.h"
#include "client/ui_help.h"

#include <ncurses.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef enum {
    MI_PLAY,
    MI_NAME,
    MI_SERVER,
    MI_HELP,
    MI_LOG,
    MI_QUIT,
    MI_COUNT
} menu_item_t;

static const char *MENU_LABELS[MI_COUNT] = {
    "Joaca (cauta adversar)",
    "Schimba numele",
    "Schimba serverul",
    "Ajutor / Reguli",
    "Jurnal",
    "Iesire",
};

static const char *LOGO[] = {
    "   /\\_/\\      E X P L O D I N G   K I T T E N S",
    "  ( o.o )     Pisicile explozive",
    "   > ^ <      client-server TCP / ncurses",
};
#define LOGO_LINES (int)(sizeof(LOGO) / sizeof(LOGO[0]))

static void draw_lobby(const client_config_t *cfg, int selected)
{
    int menu_w = 34, menu_h = MI_COUNT + 4;
    int info_w = 34, info_h = menu_h;
    int total_w = menu_w + 2 + info_w;
    int x0 = (COLS - total_w) / 2;
    int y_logo = 3;
    int y_menu = y_logo + LOGO_LINES + 3;

    erase();
    ui_header("Exploding Kittens - Lobby");

    attron(COLOR_PAIR(CP_TITLE) | A_BOLD);
    for (int i = 0; i < LOGO_LINES; i++)
        mvprintw(y_logo + i, x0, "%s", LOGO[i]);
    attroff(COLOR_PAIR(CP_TITLE) | A_BOLD);

    /* meniul */
    ui_box(y_menu, x0, menu_h, menu_w, "Meniu");
    for (int i = 0; i < MI_COUNT; i++) {
        int y = y_menu + 2 + i;
        if (i == selected) {
            attron(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
            mvprintw(y, x0 + 2, " > %-*s", menu_w - 7, MENU_LABELS[i]);
            attroff(COLOR_PAIR(CP_HIGHLIGHT) | A_BOLD);
        } else {
            mvprintw(y, x0 + 2, "   %-*s", menu_w - 7, MENU_LABELS[i]);
        }
    }

    /* profilul jucatorului */
    {
        int ix = x0 + menu_w + 2;
        ui_box(y_menu, ix, info_h, info_w, "Profil");
        mvprintw(y_menu + 2, ix + 2, "Nume:   ");
        attron(A_BOLD);
        printw("%.*s", info_w - 12, cfg->name);
        attroff(A_BOLD);
        mvprintw(y_menu + 3, ix + 2, "Server: ");
        attron(A_BOLD);
        printw("%.*s:%u", info_w - 18, cfg->host, (unsigned)cfg->port);
        attroff(A_BOLD);
        attron(A_DIM);
        mvprintw(y_menu + 5, ix + 2, "Serverul te va cupla");
        mvprintw(y_menu + 6, ix + 2, "cu primul jucator liber.");
        attroff(A_DIM);
    }

    ui_footer("Sus/Jos Navigare | Enter Selecteaza | H Ajutor | L Jurnal | Q Iesire");
    refresh();
}

static void edit_server(client_config_t *cfg)
{
    char buf[CLIENT_MAX_HOST_LEN + 8];
    char *colon;
    long port;

    snprintf(buf, sizeof(buf), "%s:%u", cfg->host, (unsigned)cfg->port);
    if (!ui_input("Server", "Adresa serverului (host:port):", buf, sizeof(buf)))
        return;

    colon = strrchr(buf, ':');
    if (colon != NULL) {
        *colon = '\0';
        port = strtol(colon + 1, NULL, 10);
    } else {
        port = cfg->port; /* doar host-ul a fost schimbat */
    }
    if (port <= 0 || port > 65535 || buf[0] == '\0' || strlen(buf) >= sizeof(cfg->host)) {
        ui_message("Eroare", "Format invalid. Exemplu: 127.0.0.1:5000");
        return;
    }
    memcpy(cfg->host, buf, strlen(buf) + 1);
    cfg->port = (uint16_t)port;
}

lobby_result_t ui_lobby_run(client_config_t *cfg)
{
    int selected = MI_PLAY;

    nodelay(stdscr, FALSE);
    for (;;) {
        int ch;

        if (ui_check_size())
            draw_lobby(cfg, selected);
        ch = getch();

        switch (ch) {
        case KEY_UP:
        case 'k':
            selected = (selected + MI_COUNT - 1) % MI_COUNT;
            break;
        case KEY_DOWN:
        case 'j':
            selected = (selected + 1) % MI_COUNT;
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
            return LOBBY_QUIT;
        case '\n':
        case KEY_ENTER:
            switch ((menu_item_t)selected) {
            case MI_PLAY:
                return LOBBY_PLAY;
            case MI_NAME:
                if (ui_input("Nume", "Numele tau (fara spatii):", cfg->name, sizeof(cfg->name)))
                    log_add(LOG_SYSTEM, "Nume schimbat in %s", cfg->name);
                break;
            case MI_SERVER:
                edit_server(cfg);
                break;
            case MI_HELP:
                ui_help_run(HELP_TAB_RULES);
                break;
            case MI_LOG:
                ui_help_run(HELP_TAB_LOG);
                break;
            case MI_QUIT:
                return LOBBY_QUIT;
            case MI_COUNT:
                break;
            }
            break;
        default:
            break;
        }
    }
}

/* ------------------------------------------------------------------
 * Ecranul de asteptare a adversarului
 * ------------------------------------------------------------------ */

static void draw_wait(const game_view_t *view, int tick)
{
    static const char SPINNER[] = "|/-\\";
    int w = 50, h = 7;
    int y = (LINES - h) / 2, x = (COLS - w) / 2;

    erase();
    ui_header("Exploding Kittens - Lobby");
    ui_box(y, x, h, w, "Matchmaking");
    mvprintw(y + 2, x + 3, "Salut, ");
    attron(A_BOLD);
    printw("%.*s", w - 14, view->my_name);
    attroff(A_BOLD);
    mvprintw(y + 4, x + 3, "%c  Se asteapta un adversar...", SPINNER[tick % 4]);
    ui_footer("Q / Esc Anuleaza | H Ajutor | L Jurnal");
    refresh();
}

wait_result_t ui_lobby_wait(net_conn_t *conn, game_view_t *view)
{
    char line[EK_MAX_LINE_LEN];
    int tick = 0;

    for (;;) {
        struct pollfd pfds[2] = {
            {.fd = conn->fd, .events = POLLIN},
            {.fd = STDIN_FILENO, .events = POLLIN},
        };
        int ch;

        while (net_pop_line(conn, line, sizeof(line))) {
            view_event_t ev = game_view_apply(view, line);
            if (ev == VIEW_EV_PAIRED)
                return WAIT_PAIRED;
            if (ev == VIEW_EV_ERROR) {
                ui_message("Eroare de la server", log_get(log_count() - 1, NULL));
                return WAIT_ERROR;
            }
        }

        if (ui_check_size())
            draw_wait(view, tick++);

        if (poll(pfds, 2, 150) < 0)
            pfds[0].revents = 0; /* EINTR (ex. resize) */

        if (pfds[0].revents & (POLLIN | POLLHUP | POLLERR)) {
            if (net_fill(conn) <= 0) {
                log_add(LOG_ERROR, "Conexiunea cu serverul s-a inchis");
                ui_message("Eroare", "Conexiunea cu serverul s-a inchis.");
                return WAIT_ERROR;
            }
        }

        nodelay(stdscr, TRUE);
        while ((ch = getch()) != ERR) {
            if (ch == 'q' || ch == 'Q' || ch == KEY_ESCAPE) {
                /* inchidem direct conexiunea: serverul detecteaza EOF */
                nodelay(stdscr, FALSE);
                log_add(LOG_SYSTEM, "Cautare anulata");
                return WAIT_CANCELLED;
            }
            if (ch == 'h' || ch == 'H')
                ui_help_run(HELP_TAB_RULES);
            else if (ch == 'l' || ch == 'L')
                ui_help_run(HELP_TAB_LOG);
            nodelay(stdscr, TRUE);
        }
        nodelay(stdscr, FALSE);
    }
}
