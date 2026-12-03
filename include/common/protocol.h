#ifndef EK_COMMON_PROTOCOL_H
#define EK_COMMON_PROTOCOL_H

#include <stddef.h>

/*
 * Protocol text, o comanda pe linie, terminata cu '\n':
 *     <COMANDA> [argumente separate prin spatiu]
 *
 * Client -> Server
 *     HELLO <nume>          identificare jucator
 *     PLAY <index>          joaca cartea de pe pozitia <index> din mana
 *     DRAW                  trage o carte (termina tura)
 *     REMATCH               cere un meci nou cu acelasi adversar
 *     QUIT                  paraseste jocul
 *
 * Server -> Client
 *     WELCOME <nume>        nume acceptat
 *     WAIT                  se asteapta un adversar
 *     PAIRED <adversar>     adversar gasit, incepe meciul
 *     HAND <c1> <c2> ...    mana curenta (coduri card_type_t)
 *     DECK <n>              numarul de carti din pachet
 *     OPPCARDS <n>          numarul de carti din mana adversarului
 *     TURN <nume>           al cui este randul
 *     INFO <text>           mesaj pentru jurnal
 *     ERROR <text>          eroare
 *     OPPLEFT               adversarul s-a deconectat
 *     GAMEOVER <castigator> meci terminat
 */

#define EK_DEFAULT_PORT 5000
#define EK_MAX_NAME_LEN 32
#define EK_MAX_LINE_LEN 512
#define EK_MAX_HAND     64

/* Client -> Server */
#define CMD_HELLO    "HELLO"
#define CMD_PLAY     "PLAY"
#define CMD_DRAW     "DRAW"
#define CMD_REMATCH  "REMATCH"
#define CMD_QUIT     "QUIT"

/* Server -> Client */
#define MSG_WELCOME  "WELCOME"
#define MSG_WAIT     "WAIT"
#define MSG_PAIRED   "PAIRED"
#define MSG_HAND     "HAND"
#define MSG_DECK     "DECK"
#define MSG_OPPCARDS "OPPCARDS"
#define MSG_TURN     "TURN"
#define MSG_INFO     "INFO"
#define MSG_ERROR    "ERROR"
#define MSG_OPPLEFT  "OPPLEFT"
#define MSG_GAMEOVER "GAMEOVER"

/*
 * Imparte o linie in comanda si argumente.
 * cmd primeste primul cuvant, args pointeaza la restul liniei (sau "").
 * Returneaza 0 la succes, -1 daca linia e goala.
 */
int proto_split(const char *line, char *cmd, size_t cmd_size, const char **args);

/* Valideaza un nume de jucator (1..EK_MAX_NAME_LEN caractere, fara spatii). */
int proto_valid_name(const char *name);

#endif /* EK_COMMON_PROTOCOL_H */
