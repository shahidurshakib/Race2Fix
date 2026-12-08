#include <stdarg.h>
#include "sync.h"

static pthread_mutex_t log_lock = PTHREAD_MUTEX_INITIALIZER;

double now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1e3 + t.tv_nsec / 1e6;
}

/* The only output path used by scenarios, so lines never interleave. */
void log_event(const char *fmt, ...) {
    va_list ap;
    PCHECK(pthread_mutex_lock(&log_lock));
    printf("[%.3f] ", now_ms());
    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    putchar('\n');
    fflush(stdout);
    PCHECK(pthread_mutex_unlock(&log_lock));
}
