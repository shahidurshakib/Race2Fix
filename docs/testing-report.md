# Testing report

| Suite | Passed | Failed |
|--|--|--|
| C tests (repeated) | 26 | 0 |
| Bridge / integration | 39 | 0 |
| Browser, mobile 390px | 29 | 0 |
| Browser, desktop 1280px | 29 | 0 |

Helgrind: logs present; read them and record findings in helgrind-report.md.
ThreadSanitizer: raw logs in tsan-*.txt.
Not tested: visual appearance, real phones, WSL2.

# Test results (20 runs each)

| ID | Objective | Configuration | Expected exit | Matching runs | Status |
|--|--|--|--|--|--|
| T01 | Unsafe counter completes | `race unsafe 8 100000` | 0 or 1 | 20/20 | PASS |
| T02 | Safe counter is exact | `race safe 8 100000` | 0 | 20/20 | PASS |
| T03 | Safe producer-consumer | `pc safe 4 2000 8` | 0 | 20/20 | PASS |
| T04 | No overflow, 1-slot buffer | `pc safe 8 500 1` | 0 | 20/20 | PASS |
| T05 | No underflow, large buffer | `pc safe 8 500 64` | 0 | 20/20 | PASS |
| T06 | Unsafe producer-consumer completes | `pc unsafe 4 2000 4` | 0 or 1 | 20/20 | PASS |
| T07 | Reject zero threads | `race safe 0 10` | 2 | 20/20 | PASS |
| T08 | Reject non-numeric input | `race safe abc 10` | 2 | 20/20 | PASS |
| T09 | Reject oversized buffer | `pc safe 2 10 5000` | 2 | 20/20 | PASS |
| T10 | Single-thread boundary | `race safe 1 1000` | 0 | 20/20 | PASS |
| T11 | Create and join max threads | `pc safe 64 100 16` | 0 | 20/20 | PASS |
| T12 | Log lines never interleave | `pc safe 4 5 2 slow` | 0 | 20/20 | PASS |
| T13 | Menu rejects bad choice, then runs | `piped menu input` | 0 | 20/20 | PASS |
| T14 | Naive philosophers deadlock | `dining unsafe 1` | 1 | 20/20 | PASS |
| T15 | Ordered forks finish | `dining safe 200` | 0 | 20/20 | PASS |
| T16 | Reader priority starves writer | `rw unsafe 8` | 1 | 20/20 | PASS |
| T17 | FIFO policy serves writer | `rw safe 8` | 0 | 20/20 | PASS |
| T18 | Benchmark counts are exact | `bench 4 10000 3` | 0 | 20/20 | PASS |
| T19 | Reject bad benchmark input | `bench 4 0 3` | 2 | 20/20 | PASS |
| T20 | CSV has header and 6 rows | `bench 2 1000 2` | 0 | 20/20 | PASS |
| T21 | One thread never waits | `race safe 1 1000` | 0 | 20/20 | PASS |
| T22 | Unsafe counter takes no lock | `race unsafe 4 1000` | 0 | 20/20 | PASS |
| T23 | Contended mutex wait is measured | `race safe 4 3 slow` | 0 | 20/20 | PASS |
| T24 | Buffer waiting is measured | `pc safe 2 2 1 slow` | 0 | 20/20 | PASS |
| T25 | PC acquisition count is exact | `pc safe 2 100 4` | 0 | 20/20 | PASS |
| T26 | PC semaphore and mutex events logged | `pc safe 2 2 1 slow` | 0 | 20/20 | PASS |

Observation (not pass/fail): lost updates appeared in 5/20 unsafe counter runs.
