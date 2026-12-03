#include "client/client.h"
#include "client/client_net.h"
#include "client/game_view.h"
#include "client/log.h"
#include "client/ui.h"
#include "client/ui_game.h"
#include "client/ui_lobby.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void usage(const char *prog)
{
    fprintf(stderr, "Utilizare: %s [-s host] [-p port] [-n nume]\n", prog);
}

static int parse_args(int argc, char **argv, client_config_t *cfg)
{
    const char *user = getenv("USER");
    int opt;

    snprintf(cfg->name, sizeof(cfg->name), "%s", user && *user ? user : "jucator");
    snprintf(cfg->host, sizeof(cfg->host), "127.0.0.1");
    cfg->port = EK_DEFAULT_PORT;

    while ((opt = getopt(argc, argv, "s:p:n:h")) != -1) {
        long port;
        switch (opt) {
        case 's':
            snprintf(cfg->host, sizeof(cfg->host), "%s", optarg);
            break;
        case 'p':
            port = strtol(optarg, NULL, 10);
            if (port <= 0 || port > 65535) {
                fprintf(stderr, "Port invalid: %s\n", optarg);
                return -1;
            }
            cfg->port = (uint16_t)port;
            break;
        case 'n':
            if (!proto_valid_name(optarg)) {
                fprintf(stderr, "Nume invalid (1-%d caractere, fara spatii)\n", EK_MAX_NAME_LEN);
                return -1;
            }
            snprintf(cfg->name, sizeof(cfg->name), "%s", optarg);
            break;
        default:
            usage(argv[0]);
            return -1;
        }
    }
    return 0;
}

/* Un ciclu complet: conectare -> asteptare adversar -> joc. */
static void play_session(const client_config_t *cfg)
{
    net_conn_t conn;
    game_view_t view;
    char err[128];

    log_add(LOG_SYSTEM, "Conectare la %s:%u...", cfg->host, (unsigned)cfg->port);
    if (client_connect(cfg->host, cfg->port, &conn, err, sizeof(err)) != 0) {
        log_add(LOG_ERROR, "%s", err);
        ui_message("Eroare de conectare", err);
        return;
    }

    game_view_init(&view, cfg->name);
    client_send_hello(&conn, cfg->name);

    if (ui_lobby_wait(&conn, &view) == WAIT_PAIRED)
        ui_game_run(&conn, &view);

    net_close(&conn);
    log_add(LOG_SYSTEM, "Deconectat de la server");
}

int main(int argc, char **argv)
{
    client_config_t cfg;

    if (parse_args(argc, argv, &cfg) != 0)
        return EXIT_FAILURE;

    signal(SIGPIPE, SIG_IGN);
    if (ui_init() != 0) {
        fprintf(stderr, "Nu pot initializa ncurses\n");
        return EXIT_FAILURE;
    }
    log_add(LOG_SYSTEM, "Client pornit");

    while (ui_lobby_run(&cfg) == LOBBY_PLAY)
        play_session(&cfg);

    ui_shutdown();
    return EXIT_SUCCESS;
}
