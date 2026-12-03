cmake_minimum_required(VERSION 3.10)
project(ExplodingKittens C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

# Proiectul foloseste doar API-uri POSIX (socket, pthread, poll, ncurses).
# Pe Linux (glibc) trebuie cerute explicit; pe macOS / BSD sunt vizibile implicit,
# iar _POSIX_C_SOURCE le-ar ascunde pe cele BSD (ex. setsockopt flags).
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    add_compile_definitions(_POSIX_C_SOURCE=200809L _DEFAULT_SOURCE)
elseif(APPLE)
    add_compile_definitions(_DARWIN_C_SOURCE)
endif()

find_package(Threads REQUIRED)
set(CURSES_NEED_NCURSES TRUE)
find_package(Curses REQUIRED)

# ---------------------------------------------------------------
# Biblioteca comuna (folosita si de client si de server)
# ---------------------------------------------------------------
add_library(ek_common STATIC
    src/common/cards.c
    src/common/net.c
    src/common/protocol.c
)
target_include_directories(ek_common PUBLIC ${CMAKE_SOURCE_DIR}/include)

# ---------------------------------------------------------------
# Server: logica de joc, accepta conexiuni, jocuri in paralel
# ---------------------------------------------------------------
add_executable(ek_server
    src/server/main.c
    src/server/server.c
    src/server/matchmaking.c
    src/server/game.c
    src/server/deck.c
)
target_link_libraries(ek_server PRIVATE ek_common Threads::Threads)

# ---------------------------------------------------------------
# Client: doar interfata ncurses, fara logica de joc
# ---------------------------------------------------------------
add_executable(ek_client
    src/client/main.c
    src/client/client_net.c
    src/client/game_view.c
    src/client/log.c
    src/client/ui.c
    src/client/ui_lobby.c
    src/client/ui_game.c
    src/client/ui_help.c
)
target_include_directories(ek_client PRIVATE ${CURSES_INCLUDE_DIRS})
target_link_libraries(ek_client PRIVATE ek_common ${CURSES_LIBRARIES})
