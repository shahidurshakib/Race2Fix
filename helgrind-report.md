# Helgrind report
**Not run yet.** Valgrind was not installed in the build environment, so no results are claimed.

## Run on Linux/WSL2
    sudo apt update && sudo apt install build-essential valgrind
    cd Race2Fix
    make helgrind

Raw logs are written to `docs/helgrind-<scenario>-<mode>.txt`. Exit 99 means Helgrind reported
errors; 0 or 1 means none (1 is the program's own "bug observed" code). Anything else means the run failed.

## Reading the logs
Look for "Possible data race" and "lock order" messages and note the source line. Read every warning,
including any in safe modes, before calling it a false positive. Timing under Valgrind differs
greatly, so do not quote waiting times from these runs.

## Results (fill in after running)
| Run | Exit | Error summary |
|--|--|--|

## Script validation (not a Helgrind result)
Checked in the build environment: shell syntax, the missing-Valgrind message (exit 127), and
log/exit handling with a stand-in `valgrind` that returned success, errors (99) and failure.
