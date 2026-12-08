#include "extra.h"

static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cv = PTHREAD_COND_INITIALIZER;
static const Config *cfg;
static int readers, writing, waiting_r, waiting_w, stopped, starved, blocked;
static long next_ticket, serving, reads;
static double deadline, writer_wait, rwait_sum, rwait_max;
static int scale;

static void show(const char *what) { /* caller holds m */
    if (cfg->slow) log_event("%s active_r=%d waiting_r=%d writer=%d waiting_w=%d",
                             what, readers, waiting_r, writing, waiting_w);
}

/* safe: tickets give FIFO order, so later readers cannot pass a waiting writer.
 * unsafe: readers only wait for an ACTIVE writer (reader priority). */
static double enter(int writer) {
    double b = now_ms();
    int was = 0;
    PCHECK(pthread_mutex_lock(&m));
    long mine = next_ticket++;
    writer ? waiting_w++ : waiting_r++;
    while (writing || (writer && readers) || (cfg->safe && mine != serving)) {
        was = 1;
        PCHECK(pthread_cond_wait(&cv, &m));
    }
    double w = now_ms() - b;
    blocked += was;
    serving++;
    if (writer) {
        waiting_w--; writing = 1; writer_wait = w; starved = stopped > 0;
        show("WRITER enters");
    } else {
        waiting_r--; readers++; reads++; rwait_sum += w;
        if (w > rwait_max) rwait_max = w;
        show("READER enters");
    }
    PCHECK(pthread_cond_broadcast(&cv));
    PCHECK(pthread_mutex_unlock(&m));
    return w;
}

static void leave(int writer) {
    PCHECK(pthread_mutex_lock(&m));
    if (writer) writing = 0; else readers--;
    show(writer ? "WRITER leaves" : "READER leaves");
    PCHECK(pthread_cond_broadcast(&cv));
    PCHECK(pthread_mutex_unlock(&m));
}

static void *reader(void *p) {
    usleep(*(int *)p * 20000 * scale / cfg->threads); /* stagger so reads overlap */
    while (now_ms() < deadline) {
        enter(0);
        usleep(20000 * scale);
        leave(0);
    }
    PCHECK(pthread_mutex_lock(&m));
    stopped++;
    PCHECK(pthread_mutex_unlock(&m));
    return NULL;
}

static void *writer(void *p) {
    (void)p;
    usleep(60000 * scale);
    enter(1);
    usleep(5000);
    leave(1);
    return NULL;
}

int run_rw(const Config *c) {
    pthread_t t[33];
    int id[32];
    cfg = c;
    scale = c->slow ? 5 : 1;
    readers = writing = waiting_r = waiting_w = stopped = starved = blocked = 0;
    next_ticket = serving = reads = 0;
    writer_wait = rwait_sum = rwait_max = 0;
    double begin = now_ms();
    deadline = begin + 500 * scale;
    for (int i = 0; i < c->threads; i++) {
        id[i] = i;
        PCHECK(pthread_create(&t[i], NULL, reader, &id[i]));
    }
    PCHECK(pthread_create(&t[c->threads], NULL, writer, NULL));
    for (int i = 0; i <= c->threads; i++) PCHECK(pthread_join(t[i], NULL));
    double ms = now_ms() - begin;
    log_event("RESULT scenario=rw mode=%s writer_starved=%s writer_wait_ms=%.3f reads=%ld "
              "blocked=%d avg_reader_wait_ms=%.3f max_reader_wait_ms=%.3f ops_per_s=%.0f "
              "time_ms=%.3f", c->safe ? "safe" : "unsafe", starved ? "yes" : "no", writer_wait,
              reads, blocked, reads ? rwait_sum / reads : 0, rwait_max,
              (reads + 1) / (ms / 1000), ms);
    return starved;
}
