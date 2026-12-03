#include "common/protocol.h"

#include <ctype.h>
#include <string.h>

int proto_split(const char *line, char *cmd, size_t cmd_size, const char **args)
{
    size_t i = 0;

    while (*line == ' ')
        line++;
    if (*line == '\0')
        return -1;

    while (line[i] != '\0' && line[i] != ' ' && i + 1 < cmd_size) {
        cmd[i] = line[i];
        i++;
    }
    cmd[i] = '\0';

    line += i;
    while (*line == ' ')
        line++;
    *args = line;
    return 0;
}

int proto_valid_name(const char *name)
{
    size_t len = strlen(name);

    if (len == 0 || len > EK_MAX_NAME_LEN)
        return 0;
    for (size_t i = 0; i < len; i++) {
        if (!isgraph((unsigned char)name[i]))
            return 0;
    }
    return 1;
}
