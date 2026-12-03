#ifndef EK_CLIENT_LOG_H
#define EK_CLIENT_LOG_H

/* Jurnal circular de mesaje, afisat in ecranul de joc si in Help/Log. */

#define LOG_MAX_ENTRIES 256
#define LOG_ENTRY_LEN   160

typedef enum {
    LOG_INFO,
    LOG_ERROR,
    LOG_SYSTEM
} log_level_t;

void log_add(log_level_t level, const char *fmt, ...)
    __attribute__((format(printf, 2, 3)));
void log_clear(void);

/* Numarul de intrari (maxim LOG_MAX_ENTRIES). */
int log_count(void);

/* Intrarea i (0 = cea mai veche). */
const char *log_get(int i, log_level_t *level);

#endif /* EK_CLIENT_LOG_H */
