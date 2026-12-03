# SO2_PROIECT
Proiectul de la SO2

## Exploding Kittens (Pisicile explozive) – client-server TCP

Proiect pentru Sisteme de Operare 2. Serverul conține logica de joc și gestionează
mai multe meciuri în paralel (un thread per meci). Clientul este doar o interfață
ncurses: nu aplică nicio regulă, doar afișează ce primește de la server.

### Compilare

```sh
cmake -S . -B build
cmake --build build
```

Dependențe: gcc, CMake ≥ 3.10, ncurses (`libncurses-dev` / `ncurses-devel`), pthreads.

### Rulare

```sh
./build/ek_server -p 5000                      # serverul
./build/ek_client -s 127.0.0.1 -p 5000 -n ana  # client 1
./build/ek_client -s 127.0.0.1 -p 5000 -n dan  # client 2 (alt terminal)
```

Terminalul trebuie să aibă minim 80x24.

### Capturi de ecran

Capturi reale ale clientului (terminal 100x30), cu doi jucători conectați la același server.

**Lobby** – meniul principal și profilul jucătorului

![Lobby](docs/screenshots/01-lobby.png)

**Așteptare adversar** – până când serverul cuplează doi jucători

![Asteptare](docs/screenshots/02-asteptare.png)

**Joc** – masa de joc, mâna ta, cartea selectată și jurnalul (vederea lui `ana`)

![Joc](docs/screenshots/03-joc.png)

**Joc** – același meci, din perspectiva adversarului (`bogdan`, care e la rând)

![Joc adversar](docs/screenshots/03-joc-adversar.png)

**Confirmare ieșire din meci**

![Confirmare iesire](docs/screenshots/04-confirmare-iesire.png)

**Ajutor / Jurnal** – taburile Reguli, Cărți și Jurnal

![Reguli](docs/screenshots/05-ajutor-reguli.png)
![Carti](docs/screenshots/06-ajutor-carti.png)
![Jurnal](docs/screenshots/07-jurnal.png)

### Structura proiectului

```
include/
  common/   cards.h, protocol.h, net.h         - partajate client/server
  server/   server.h, matchmaking.h, game.h, deck.h, player.h
  client/   client.h, client_net.h, game_view.h, log.h,
            ui.h, ui_lobby.h, ui_game.h, ui_help.h
Proiect/    prototipul initial ncurses (nu face parte din build-ul CMake)
src/
  common/   cards.c, protocol.c, net.c
  server/   main.c, server.c, matchmaking.c, game.c, deck.c
  client/   main.c, client_net.c, game_view.c, log.c,
            ui.c, ui_lobby.c, ui_game.c, ui_help.c
```

| Modul | Rol |
|---|---|
| `common/cards` | tipurile de cărți, nume, descrieri, număr în pachet (56) |
| `common/protocol` | comenzile text ale protocolului |
| `common/net` | trimitere/citire pe linii peste TCP |
| `server/server` | `socket/bind/listen/accept`, thread de handshake per client |
| `server/matchmaking` | cuplează câte doi jucători, pornește thread-ul de joc |
| `server/game` | starea meciului, pregătire, rematch; **logica de joc = TODO** |
| `server/deck` | operații pe pachet: amestecare, tragere, inserare |
| `client/ui_lobby` | meniul de lobby + ecranul de așteptare a adversarului |
| `client/ui_game` | tabla de joc: masa, mâna ta, carte selectată, jurnal |
| `client/ui_help` | ecranul de Ajutor/Jurnal (taburi: Reguli, Cărți, Jurnal) |
| `client/game_view` | starea afișată, completată doar din mesajele serverului |

### Protocol

Text, câte o comandă pe linie (detalii în `include/common/protocol.h`).

| Client → Server | Server → Client |
|---|---|
| `HELLO <nume>` | `WELCOME <nume>`, `WAIT`, `PAIRED <adversar>` |
| `PLAY <index>` | `HAND <c1> <c2> ...`, `DECK <n>`, `OPPCARDS <n>` |
| `DRAW` | `TURN <nume>`, `INFO <text>`, `ERROR <text>` |
| `REMATCH` | `OPPLEFT`, `GAMEOVER <castigator>` |
| `QUIT` | |

### Ramuri git

- `main` – versiuni stabile, predate la milestone-uri
- `dev` – dezvoltare curentă; se face merge în `main` când e gata

### Ce urmează (TODO)

- `game_play_card()` – efectele cărților, perioada de Nope, perechi de pisici
- `game_draw_card()` – tragere, Exploding Kitten / Defuse, sfârșitul meciului (`GAMEOVER`)
- `game_next_turn()` – ture multiple după Attack
- comenzi suplimentare de protocol (alegerea poziției la Defuse, Favor, See The Future)
