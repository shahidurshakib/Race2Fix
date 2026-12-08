# ThreadSanitizer report
Command: `make tsan`. Raw tool output is in `docs/tsan-*.txt`.

## Observed (this build environment, 1 CPU)
| Run | Exit | Warnings |
|--|--|--|
| race unsafe | 66 | 2 |
| race safe | 0 | 0 |
| pc unsafe | 66 | 8 |
| pc safe | 0 | 0 |

## Interpretation
- Race: threads access the global `counter` at race_condition.c:22 (`counter++`) with no ordering between them.
- `counter++` is load, add, store. T1 loads 5, T2 loads 5, T1 stores 6, T2 stores 6: one update is lost.
- TSan flags accesses to the same memory, at least one a write, with no happens-before relation. It can warn even when the final total is correct.
- Fix: the mutex orders each load-add-store. In producer-consumer, `empty`/`full` limit slot use and the mutex protects the indexes and count.
- A clean run covers only the paths executed; it is not a proof.

## Second round
race unsafe: 2 warnings; pc unsafe: 6; race/pc safe: 0. Dining and readers-writers (both modes): 0.
Their "unsafe" modes show deadlock and starvation, which are not data races, so a clean TSan run is expected.
Warning counts vary between runs; the table above is from the first round.
