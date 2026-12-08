# Helgrind Testing Report

**Status:** Executed on Ubuntu under WSL2.

**Test date:** 8 December 2026

## Environment

- Operating System: Ubuntu on WSL2
- WSL Version: 2
- GCC: 15.2.0
- Valgrind: 3.26.0
- Build flags: -Wall -Wextra -pthread -O1 -g

## Test Results

| Scenario | Mode | Configuration | Exit | Helgrind errors |
|---|---|---|---:|---:|
| Race Condition | Unsafe | 2 threads, 100 iterations | 99 | 2 |
| Race Condition | Safe | 2 threads, 100 iterations | 0 | 0 |
| Producer-Consumer | Unsafe | 2 producers, 2 consumers, 50 iterations, buffer 4 | 99 | 159 |
| Producer-Consumer | Safe | 2 producers, 2 consumers, 50 iterations, buffer 4 | 0 | 0 |
| Dining Philosophers | Unsafe | 1 philosopher | 1 | 0 |
| Dining Philosophers | Safe | 5 philosophers | 0 | 0 |
| Readers-Writers | Unsafe | 2 threads | 1 | 0 |
| Readers-Writers | Safe | 2 threads | 0 | 0 |

## Analysis

- Race Condition unsafe mode produced expected race reports.
- Producer-Consumer unsafe mode produced expected race reports.
- All four safe-mode tests completed with zero Helgrind errors.
- Dining Philosophers and Readers-Writers unsafe modes produced no Helgrind errors in these test configurations. This does not prove the absence of deadlock or starvation.
- Exit code 99 indicates Helgrind-reported errors.
- Exit code 1 indicates the application's own nonzero result without Helgrind errors in these runs.

## Raw Logs

- docs/helgrind-race-unsafe.txt
- docs/helgrind-race-safe.txt
- docs/helgrind-pc-unsafe.txt
- docs/helgrind-pc-safe.txt
- docs/helgrind-dining-unsafe.txt
- docs/helgrind-dining-safe.txt
- docs/helgrind-rw-unsafe.txt
- docs/helgrind-rw-safe.txt

## Conclusion

All four safe-mode scenarios reported zero Helgrind errors in the tested configurations. Unsafe Race Condition and Producer-Consumer scenarios produced race reports as expected.

These results apply to the tested configurations and do not establish the absence of every possible concurrency defect.
