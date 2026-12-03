#ifndef EK_SERVER_SERVER_H
#define EK_SERVER_SERVER_H

#include <stdint.h>

/*
 * Porneste serverul: asculta pe portul dat si accepta conexiuni.
 * Fiecare client primeste un thread de "handshake" (HELLO <nume>),
 * apoi este trimis la matchmaking. Functia nu se intoarce decat la eroare.
 */
int server_run(uint16_t port);

/* Log thread-safe pe stdout, cu timestamp. */
void srv_log(const char *fmt, ...) __attribute__((format(printf, 1, 2)));

#endif /* EK_SERVER_SERVER_H */
