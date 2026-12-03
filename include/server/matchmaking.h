#ifndef EK_SERVER_MATCHMAKING_H
#define EK_SERVER_MATCHMAKING_H

#include "server/player.h"

/*
 * Adauga un jucator identificat in coada de asteptare.
 * Daca exista deja un jucator care asteapta, cei doi sunt cuplati
 * si se porneste un thread nou de joc (jocuri in paralel).
 * Altfel jucatorului i se trimite WAIT.
 * Matchmaking-ul preia ownership-ul asupra lui p.
 */
void matchmaking_add(player_t *p);

#endif /* EK_SERVER_MATCHMAKING_H */
