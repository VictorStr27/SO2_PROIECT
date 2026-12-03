#include "common/protocol.h"
#include "server/server.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static void usage(const char *prog)
{
    fprintf(stderr, "Utilizare: %s [-p port]\n", prog);
}

int main(int argc, char **argv)
{
    long port = EK_DEFAULT_PORT;
    int opt;

    while ((opt = getopt(argc, argv, "p:h")) != -1) {
        switch (opt) {
        case 'p':
            port = strtol(optarg, NULL, 10);
            if (port <= 0 || port > 65535) {
                fprintf(stderr, "Port invalid: %s\n", optarg);
                return EXIT_FAILURE;
            }
            break;
        default:
            usage(argv[0]);
            return opt == 'h' ? EXIT_SUCCESS : EXIT_FAILURE;
        }
    }

    signal(SIGPIPE, SIG_IGN);
    return server_run((uint16_t)port) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
