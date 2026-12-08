#ifndef SYNC_H
#define SYNC_H
#include <errno.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

/* pthread calls return an error number; semaphore calls return -1 and set errno */
#define PCHECK(c) do { int e_ = (c); if (e_) { fprintf(stderr, "%s: %s\n", #c, strerror(e_)); exit(3); } } while (0)
#define SCHECK(c) do { if ((c) == -1) { perror(#c); exit(3); } } while (0)

typedef struct { int safe, slow, threads, iters, buffer; } Config;

void log_event(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
double now_ms(void);
int run_race(const Config *c); /* 0 = correct, 1 = bug observed */
int run_pc(const Config *c);
#endif
