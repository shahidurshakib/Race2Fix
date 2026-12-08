#include "wait.h"

static volatile long counter; /* volatile keeps each load/store; it does NOT make them atomic */
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_barrier_t start;

typedef struct { int id; const Config *c; Wait w; } Arg;

static void *worker(void *p) {
    Arg *a = p;
    pthread_barrier_wait(&start); /* start together to increase overlap */
    for (int i = 0; i < a->c->iters; i++) {
        if (a->c->safe) wait_lock(&lock, &a->w);
        if (a->c->slow) {
            long reg = counter; /* load */
            log_event("T%d LOAD %ld", a->id, reg);
            usleep(100000);
            reg++;              /* add */
            counter = reg;      /* store */
            log_event("T%d STORE %ld", a->id, reg);
        } else {
            counter++;
        }
        if (a->c->safe) PCHECK(pthread_mutex_unlock(&lock));
    }
    return NULL;
}

int run_race(const Config *c) {
    pthread_t t[64];
    Arg a[64]; /* one stable argument per thread, never &loop_variable */
    counter = 0;
    PCHECK(pthread_barrier_init(&start, NULL, c->threads));
    double begin = now_ms();
    for (int i = 0; i < c->threads; i++) {
        a[i] = (Arg){ .id = i, .c = c };
        PCHECK(pthread_create(&t[i], NULL, worker, &a[i]));
    }
    for (int i = 0; i < c->threads; i++) PCHECK(pthread_join(t[i], NULL));
    double ms = now_ms() - begin;
    Wait w = {0};
    for (int i = 0; i < c->threads; i++) wait_merge(&w, &a[i].w);
    PCHECK(pthread_barrier_destroy(&start));

    long expected = (long)c->threads * c->iters, lost = expected - counter;
    log_event("RESULT scenario=race mode=%s expected=%ld actual=%ld lost=%ld time_ms=%.3f "
              "acquisitions=%ld blocked=%ld total_wait_ms=%.3f avg_wait_ms=%.6f max_wait_ms=%.3f ops_per_s=%.0f",
              c->safe ? "safe" : "unsafe", expected, counter, lost, ms,
              w.n, w.blocked, w.total, w.n ? w.total / w.n : 0, w.max, expected / (ms / 1000));
    if (!c->safe && !lost)
        log_event("NOTE no lost update this run; the code is still racy. Run again with more work.");
    return lost != 0;
}
