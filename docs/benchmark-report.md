# Benchmark report
`./race2fix bench 4 200000 10` on a 1-CPU build environment. Raw data: `results/benchmarks/sample_4t_200000i_10r.csv`.

| Mechanism | Avg ms | Min ms | Max ms | Ops/s (calculated) |
|--|--|--|--|--|
| mutex | 16.299 | 14.726 | 18.551 | 49,082,860 |
| semaphore | 29.169 | 20.720 | 35.545 | 27,425,958 |
| spinlock | 20.592 | 13.077 | 25.678 | 38,850,705 |

Times are measured (first thread start to last thread end); throughput is total operations / time.
These numbers describe this machine only. A spinlock burns CPU while waiting; on one CPU, a
preempted lock holder cannot progress while others spin. Short runs vary a lot, so rerun on
your own multi-core machine before drawing conclusions.
