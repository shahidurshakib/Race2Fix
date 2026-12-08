#include "extra.h"

static int parse(const char *s, int min, int max, int *out) {
    char *end;
    errno = 0;
    long v = strtol(s, &end, 10);
    if (errno || end == s || *end || v < min || v > max) return 0;
    *out = (int)v;
    return 1;
}

static int ask(const char *label, int min, int max) {
    char line[64];
    int v;
    for (;;) {
        printf("%s [%d-%d]: ", label, min, max);
        fflush(stdout);
        if (!fgets(line, sizeof line, stdin)) exit(0);
        line[strcspn(line, "\n")] = 0;
        if (parse(line, min, max, &v)) return v;
        printf("Invalid input, try again.\n");
    }
}

static int usage(void) {
    fprintf(stderr, "usage: race2fix [race|pc safe|unsafe THREADS(1-64) ITERS(1-1000000) "
                    "[BUFFER(1-1024), pc only] [slow: ITERS<=20]]\n       race2fix bench THREADS ITERS REPS | dining MODE MEALS [slow] | rw MODE READERS(2-32) [slow]\n");
    return 2;
}

static int extras(int argc, char **argv) {
    Config c = {0};
    if (!strcmp(argv[1], "bench")) {
        int t, i, r;
        if (argc != 5 || !parse(argv[2], 1, 64, &t) || !parse(argv[3], 1, 1000000, &i) || !parse(argv[4], 1, 100, &r)) return usage();
        return run_bench(t, i, r);
    }
    int d = !strcmp(argv[1], "dining");
    if (argc < 4 || argc > 5 || (argc == 5 && strcmp(argv[4], "slow"))) return usage();
    c.safe = !strcmp(argv[2], "safe");
    c.slow = argc == 5;
    if (!c.safe && strcmp(argv[2], "unsafe")) return usage();
    if (d ? !parse(argv[3], 1, c.slow ? 20 : 100000, &c.iters) : !parse(argv[3], 2, 32, &c.threads)) return usage();
    return d ? run_dining(&c) : run_rw(&c);
}

int main(int argc, char **argv) {
    if (argc > 1) { /* scripted mode */
        if (!strcmp(argv[1], "bench") || !strcmp(argv[1], "dining") || !strcmp(argv[1], "rw")) return extras(argc, argv);
        int pc = !strcmp(argv[1], "pc"), n = pc ? 6 : 5;
        Config c = {0};
        if ((!pc && strcmp(argv[1], "race")) || (argc != n && argc != n + 1)) return usage();
        c.safe = !strcmp(argv[2], "safe");
        if (!c.safe && strcmp(argv[2], "unsafe")) return usage();
        if (!parse(argv[3], 1, 64, &c.threads) || !parse(argv[4], 1, 1000000, &c.iters)) return usage();
        if (pc && !parse(argv[5], 1, 1024, &c.buffer)) return usage();
        if (argc == n + 1) {
            if (strcmp(argv[n], "slow") || c.iters > 20) return usage();
            c.slow = 1;
        }
        return pc ? run_pc(&c) : run_race(&c);
    }
    for (;;) {
        printf("\n== Race2Fix SyncLab ==\n1) Race condition\n2) Producer-Consumer\n3) Dining Philosophers\n4) Readers-Writers\n5) Benchmark\n0) Exit\n");
        int s = ask("Scenario", 0, 5);
        if (!s) return 0;
        Config c = {0};
        if (s == 5) {
            int t = ask("Threads", 1, 64), i = ask("Iterations", 1, 1000000);
            run_bench(t, i, ask("Repetitions", 1, 100));
            continue;
        }
        c.safe = ask("Mode: 0=unsafe 1=safe", 0, 1);
        c.slow = ask("Slow motion: 0=off 1=on", 0, 1);
        if (s == 3) { c.iters = ask("Meals per philosopher", 1, c.slow ? 20 : 100000); run_dining(&c); continue; }
        if (s == 4) { c.threads = ask("Readers", 2, 32); run_rw(&c); continue; }
        c.threads = ask(s == 1 ? "Threads" : "Producers (= consumers)", 1, 64);
        c.iters = ask("Iterations per thread", 1, c.slow ? 20 : 1000000);
        if (s == 2) c.buffer = ask("Buffer size", 1, 1024);
        if (s == 1) run_race(&c); else run_pc(&c);
    }
}
