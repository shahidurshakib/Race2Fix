#include "sync.h"
int run_bench(int threads, int iters, int reps);
int run_dining(const Config *c); /* 1 = deadlock observed */
int run_rw(const Config *c);     /* 1 = writer starved */
