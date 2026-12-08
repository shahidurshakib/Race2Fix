#ifndef WAIT_H
#define WAIT_H
#include "sync.h"
/* One Wait per thread, merged after join: no extra locking, no new races.
 * The clock is read only when an acquisition would block. */
typedef struct { long n, blocked; double total, max; } Wait;

static inline void wait_note(Wait *w, double ms) {
    w->blocked++;
    w->total += ms;
    if (ms > w->max) w->max = ms;
}
static inline void wait_lock(pthread_mutex_t *m, Wait *w) {
    w->n++;
    int rc = pthread_mutex_trylock(m);
    if (rc == EBUSY) {
        double b = now_ms();
        PCHECK(pthread_mutex_lock(m));
        wait_note(w, now_ms() - b);
    } else PCHECK(rc);
}
static inline void wait_merge(Wait *to, const Wait *from) {
    to->n += from->n;
    to->blocked += from->blocked;
    to->total += from->total;
    if (from->max > to->max) to->max = from->max;
}
#endif
