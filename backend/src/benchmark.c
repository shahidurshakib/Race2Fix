#include <sys/stat.h>
#include "extra.h"

static const char *names[] = { "mutex", "semaphore", "spinlock" };
static pthread_mutex_t mx = PTHREAD_MUTEX_INITIALIZER;
static sem_t sm;
static pthread_spinlock_t sp;
static pthread_barrier_t go;
static volatile long total;
static int kind, loops;
typedef struct { double begin, end; } Span;

static void *work(void *p) {
    Span *s = p;
    pthread_barrier_wait(&go);
    s->begin = now_ms();
    for (int i = 0; i < loops; i++) {
        if (kind == 0) PCHECK(pthread_mutex_lock(&mx));
        else if (kind == 1) { while (sem_wait(&sm) == -1) if (errno != EINTR) exit(3); }
        else PCHECK(pthread_spin_lock(&sp));
        total++;
        if (kind == 0) PCHECK(pthread_mutex_unlock(&mx));
        else if (kind == 1) SCHECK(sem_post(&sm));
        else PCHECK(pthread_spin_unlock(&sp));
    }
    s->end = now_ms();
    return NULL;
}

int run_bench(int threads, int iters, int reps) {
    const char *dir = getenv("BENCH_DIR");
    if (!dir) { dir = "results/benchmarks"; mkdir("results", 0755); }
    mkdir(dir, 0755);
    char path[512];
    snprintf(path, sizeof path, "%s/bench_%ld_%d.csv", dir, (long)time(NULL), (int)getpid());
    FILE *csv = fopen(path, "w");
    if (!csv) { perror(path); return 3; }
    fprintf(csv, "mechanism,threads,iterations,repetition,time_ms,throughput_ops_per_s,total_operations\n");

    double sum[3] = {0}, lo[3], hi[3] = {0};
    long ops = (long)threads * iters;
    int wrong = 0;
    loops = iters;
    SCHECK(sem_init(&sm, 0, 1));
    PCHECK(pthread_spin_init(&sp, PTHREAD_PROCESS_PRIVATE));
    PCHECK(pthread_barrier_init(&go, NULL, threads));
    for (int r = 0; r < reps; r++)
        for (kind = 0; kind < 3; kind++) {
            pthread_t t[64];
            Span s[64];
            total = 0;
            for (int i = 0; i < threads; i++) PCHECK(pthread_create(&t[i], NULL, work, &s[i]));
            for (int i = 0; i < threads; i++) PCHECK(pthread_join(t[i], NULL));
            double b = s[0].begin, e = s[0].end;
            for (int i = 1; i < threads; i++) {
                if (s[i].begin < b) b = s[i].begin;
                if (s[i].end > e) e = s[i].end;
            }
            double ms = e - b;
            if (total != ops) wrong = 1;
            sum[kind] += ms;
            if (!r || ms < lo[kind]) lo[kind] = ms;
            if (ms > hi[kind]) hi[kind] = ms;
            fprintf(csv, "%s,%d,%d,%d,%.6f,%.0f,%ld\n", names[kind], threads, iters, r + 1,
                    ms, ops / (ms / 1000), ops);
        }
    for (int k = 0; k < 3; k++)
        log_event("RESULT scenario=bench mechanism=%s avg_ms=%.3f min_ms=%.3f max_ms=%.3f "
                  "throughput=%.0f", names[k], sum[k] / reps, lo[k], hi[k],
                  ops * reps / (sum[k] / 1000));
    PCHECK(pthread_barrier_destroy(&go));
    PCHECK(pthread_spin_destroy(&sp));
    SCHECK(sem_destroy(&sm));
    if (fclose(csv)) { perror(path); return 3; }
    log_event("CSV %s", path);
    return wrong;
}
