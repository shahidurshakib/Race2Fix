#include <sched.h>
#include "wait.h"

static int *buf, cap, in, out;
static volatile int count;
static long overflow, underflow, produced_sum, consumed_sum;
static sem_t empty, full;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t stats = PTHREAD_MUTEX_INITIALIZER; /* protects statistics only */

typedef struct { int id, producer; const Config *c; Wait sem, mtx; } Arg;

static void add(long *v, long n) {
    PCHECK(pthread_mutex_lock(&stats));
    *v += n;
    PCHECK(pthread_mutex_unlock(&stats));
}

static void ev(const Arg *a, const char *what) { /* slow mode only */
    if (a->c->slow) log_event("%s%d %s", a->producer ? "PRODUCER" : "CONSUMER", a->id, what);
}

static void wait_sem(sem_t *s, Wait *w, const Arg *a) {
    w->n++;

    double b = now_ms();

    while (sem_wait(s) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            exit(3);
        }
    }

    double elapsed = now_ms() - b;

    /*
     * Approximate blocked-time measurement.
     * Very short acquisition overhead is not counted as blocking.
     */
    if (elapsed > 0.01) {
        wait_note(w, elapsed);
        ev(a, a->producer ? "blocked on empty" : "blocked on full");
    }
}

/* Unsafe mode calls this with no protection. Indexes stay in range (modulo),
 * so the bug is logical corruption, not an out-of-bounds crash. */
static void transfer(const Arg *a, int item) {
    int n = count;
    if (a->producer) {
        if (n >= cap) add(&overflow, 1);
        int slot = in;
        if (!a->c->safe) sched_yield();
        buf[slot] = item;
        in = (slot + 1) % cap;
        count = n + 1;
        add(&produced_sum, item);
    } else {
        if (n <= 0) add(&underflow, 1);
        int slot = out;
        if (!a->c->safe) sched_yield();
        item = buf[slot];
        out = (slot + 1) % cap;
        count = n - 1;
        add(&consumed_sum, item);
    }
    if (a->c->slow) {
        log_event("%s%d item=%d buffer=%d/%d slot=%d", a->producer ? "PRODUCER" : "CONSUMER",
                  a->id, item, count, cap, ((a->producer ? in : out) + cap - 1) % cap);
        usleep(100000);
    }
}

static void *worker(void *p) {
    Arg *a = p;
    for (int i = 0; i < a->c->iters; i++) {
        if (a->c->safe) {
            /* semaphore BEFORE mutex: the reverse order can deadlock */
            ev(a, a->producer ? "waiting empty" : "waiting full");
            wait_sem(a->producer ? &empty : &full, &a->sem, a);
            ev(a, a->producer ? "got empty" : "got full");
            ev(a, "waiting mutex");
            long before = a->mtx.blocked;
            wait_lock(&lock, &a->mtx);
            ev(a, a->mtx.blocked > before ? "locked mutex after blocking" : "locked mutex");
        }
        transfer(a, a->id * a->c->iters + i + 1);
        if (a->c->safe) {
            ev(a, "unlocking mutex"); /* logged before release, so order is true */
            PCHECK(pthread_mutex_unlock(&lock));
            ev(a, a->producer ? "posting full" : "posting empty");
            SCHECK(sem_post(a->producer ? &full : &empty));
        }
    }
    return NULL;
}

int run_pc(const Config *c) {
    pthread_t t[128];
    Arg a[128];
    cap = c->buffer;
    in = out = count = 0;
    overflow = underflow = produced_sum = consumed_sum = 0;
    buf = calloc(cap, sizeof *buf);
    if (!buf) { perror("calloc"); exit(3); }
    SCHECK(sem_init(&empty, 0, cap)); /* free slots */
    SCHECK(sem_init(&full, 0, 0));    /* filled slots */

    double begin = now_ms();
    for (int i = 0; i < 2 * c->threads; i++) {
        a[i] = (Arg){ .id = i % c->threads, .producer = i < c->threads, .c = c };
        PCHECK(pthread_create(&t[i], NULL, worker, &a[i]));
    }
    for (int i = 0; i < 2 * c->threads; i++) PCHECK(pthread_join(t[i], NULL));
    double ms = now_ms() - begin;
    Wait sw = {0}, all = {0};
    for (int i = 0; i < 2 * c->threads; i++) {
        wait_merge(&sw, &a[i].sem);
        wait_merge(&all, &a[i].sem);
        wait_merge(&all, &a[i].mtx);
    }

    int bad = overflow || underflow || produced_sum != consumed_sum || count != 0;
    long items = (long)c->threads * c->iters;
    log_event("RESULT scenario=pc mode=%s items=%ld overflow=%ld underflow=%ld checksum=%s "
              "blocked=%ld time_ms=%.3f mutex_blocked=%ld acquisitions=%ld total_wait_ms=%.3f "
              "avg_wait_ms=%.6f max_wait_ms=%.3f items_per_s=%.0f", c->safe ? "safe" : "unsafe", items, overflow,
              underflow, produced_sum == consumed_sum ? "ok" : "MISMATCH", sw.blocked, ms,
              all.blocked - sw.blocked, all.n, all.total, all.n ? all.total / all.n : 0, all.max,
              items / (ms / 1000));
    SCHECK(sem_destroy(&empty));
    SCHECK(sem_destroy(&full));
    free(buf);
    return bad;
}
