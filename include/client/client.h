#ifndef EK_CLIENT_CLIENT_H
#define EK_CLIENT_CLIENT_H

#include <stdint.h>

#include "common/protocol.h"

#define CLIENT_MAX_HOST_LEN 64

/* Setarile clientului, editabile din meniul de lobby. */
typedef struct {
    char name[EK_MAX_NAME_LEN + 1];
    char host[CLIENT_MAX_HOST_LEN];
    uint16_t port;
} client_config_t;

#endif /* EK_CLIENT_CLIENT_H */
