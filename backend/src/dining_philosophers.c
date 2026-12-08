#include "extra.h"
#define N 5

static pthread_mutex_t fork_[N], st = PTHREAD_MUTEX_INITIALIZER;
static pthread_barrier_t held, tried;
static const Config *cfg;
static int meals, stuck, blocked, waits;
static double wait_sum, wait_max;

static void say(int id, const char *what) {
    if (cfg->slow) { log_event("P%d %s", id, what); usleep(50000); }
}

static void take(int id, int f) {
    double b = now_ms();
    int rc = pthread_mutex_trylock(&fork_[f]), was = rc == EBUSY;
    if (was) rc = pthread_mutex_lock(&fork_[f]);
    PCHECK(rc);
    double w = now_ms() - b;
    PCHECK(pthread_mutex_lock(&st));
    blocked += was; waits++; wait_sum += w;
    if (w > wait_max) wait_max = w;
    PCHECK(pthread_mutex_unlock(&st));
    if (cfg->slow) log_event("P%d holds fork %d", id, f);
}

static void *philosopher(void *p) {
    int id = *(int *)p, left = id, right = (id + 1) % N;
    if (!cfg->safe) {
        /* Everyone holds the left fork before anyone asks for the right one. */
        take(id, left);
        pthread_barrier_wait(&held);
        struct timespec until;
        clock_gettime(CLOCK_REALTIME, &until);
        until.tv_sec += 1; /* bounded observation, so the demo cannot hang */
        int rc = pthread_mutex_timedlock(&fork_[right], &until);
        if (rc == ETIMEDOUT) {
            PCHECK(pthread_mutex_lock(&st));
            stuck++;
            PCHECK(pthread_mutex_unlock(&st));
            log_event("P%d HUNGRY: holds fork %d, cannot get fork %d", id, left, right);
        } else PCHECK(rc);
        pthread_barrier_wait(&tried); /* nobody releases until all have given up */
        if (!rc) PCHECK(pthread_mutex_unlock(&fork_[right]));
        PCHECK(pthread_mutex_unlock(&fork_[left]));
        return NULL;
    }
    /* Resource ordering breaks circular wait: lower-numbered fork first. */
    int a = left < right ? left : right, b = left < right ? right : left;
    for (int i = 0; i < cfg->iters; i++) {
        say(id, "THINKING");
        say(id, "HUNGRY");
        take(id, a);
        take(id, b);
        say(id, "EATING");
        PCHECK(pthread_mutex_lock(&st));
        meals++;
        PCHECK(pthread_mutex_unlock(&st));
        say(id, "releasing forks");
        PCHECK(pthread_mutex_unlock(&fork_[b]));
        PCHECK(pthread_mutex_unlock(&fork_[a]));
    }
    return NULL;
}

int run_dining(const Config *c) {
    pthread_t t[N];
    int id[N];
    cfg = c;
    meals = stuck = blocked = waits = 0;
    wait_sum = wait_max = 0;
    PCHECK(pthread_barrier_init(&held, NULL, N));
    PCHECK(pthread_barrier_init(&tried, NULL, N));
    for (int i = 0; i < N; i++) PCHECK(pthread_mutex_init(&fork_[i], NULL));
    double begin = now_ms();
    for (int i = 0; i < N; i++) {
        id[i] = i;
        PCHECK(pthread_create(&t[i], NULL, philosopher, &id[i]));
    }
    for (int i = 0; i < N; i++) PCHECK(pthread_join(t[i], NULL));
    double ms = now_ms() - begin;
    for (int i = 0; i < N; i++) PCHECK(pthread_mutex_destroy(&fork_[i]));
    PCHECK(pthread_barrier_destroy(&held));
    PCHECK(pthread_barrier_destroy(&tried));
    log_event("RESULT scenario=dining mode=%s deadlock=%s meals=%d blocked=%d avg_wait_ms=%.3f "
              "max_wait_ms=%.3f meals_per_s=%.0f time_ms=%.3f", c->safe ? "safe" : "unsafe",
              stuck == N ? "yes" : "no", meals, c->safe ? blocked : stuck,
              waits ? wait_sum / waits : 0, wait_max, meals / (ms / 1000), ms);
    return stuck == N || (c->safe && meals != N * c->iters);
}
