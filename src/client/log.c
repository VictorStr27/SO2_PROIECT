#include "client/log.h"

#include <stdarg.h>
#include <stdio.h>
#include <time.h>

typedef struct {
    char text[LOG_ENTRY_LEN];
    log_level_t level;
} log_entry_t;

static log_entry_t entries[LOG_MAX_ENTRIES];
static int start = 0; /* indexul celei mai vechi intrari */
static int count = 0;

void log_add(log_level_t level, const char *fmt, ...)
{
    log_entry_t *e;
    time_t now = time(NULL);
    struct tm tm_now;
    va_list ap;
    int off;

    if (count < LOG_MAX_ENTRIES) {
        e = &entries[(start + count) % LOG_MAX_ENTRIES];
        count++;
    } else {
        /* buffer plin: suprascriem cea mai veche intrare */
        e = &entries[start];
        start = (start + 1) % LOG_MAX_ENTRIES;
    }

    localtime_r(&now, &tm_now);
    off = (int)strftime(e->text, sizeof(e->text), "[%H:%M:%S] ", &tm_now);
    va_start(ap, fmt);
    vsnprintf(e->text + off, sizeof(e->text) - (size_t)off, fmt, ap);
    va_end(ap);
    e->level = level;
}

void log_clear(void)
{
    start = 0;
    count = 0;
}

int log_count(void)
{
    return count;
}

const char *log_get(int i, log_level_t *level)
{
    const log_entry_t *e;

    if (i < 0 || i >= count)
        return "";
    e = &entries[(start + i) % LOG_MAX_ENTRIES];
    if (level)
        *level = e->level;
    return e->text;
}
