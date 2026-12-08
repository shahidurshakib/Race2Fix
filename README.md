# Race2Fix — Interactive Process Synchronization Lab

**SyncLab | A C/POSIX-Based Educational Demonstrator for Process Synchronization**

Race2Fix is an interactive process synchronization laboratory designed to demonstrate common concurrency problems, synchronization mechanisms, and their practical solutions. Built with **C, POSIX Threads, Semaphores, and React**, the project provides a hands-on environment for understanding race conditions, deadlocks, producer-consumer synchronization, and related concurrency concepts.

The platform combines a native C execution engine with a web-based interface, allowing users to explore synchronization behavior, observe execution results, and compare unsafe implementations with their synchronized counterparts.

---

## 1. Project Overview

Process synchronization is a fundamental concept in operating systems and concurrent programming. However, understanding synchronization problems through theory alone can be challenging.

Race2Fix addresses this challenge by providing an interactive environment where users can:

- Execute synchronization scenarios with configurable parameters.
- Observe race conditions and synchronization behavior.
- Compare unsafe and safe implementations.
- Explore recorded execution results through event replay.
- Examine benchmark results and performance statistics.
- Learn synchronization concepts through structured documentation.

The project is intended for academic learning, laboratory demonstrations, and operating systems coursework.

## 2. Key Features

### Core Synchronization Engine
- Five C-based synchronization scenarios.
- POSIX Threads and synchronization primitives.
- Configurable thread counts and iteration limits.
- Command-line execution with input validation.
- Unsafe and synchronized execution modes.

### Interactive Web Interface
- Home and Dashboard views.
- Interactive Labs for running synchronization experiments.
- Demo Center with replays of recorded backend executions.
- Learn section with concise educational topics.
- Test and Documentation viewers.
- Benchmark visualizations and CSV export.

### Testing and Diagnostics
- Automated C test suite.
- ThreadSanitizer integration.
- Helgrind testing support.
- Backend bridge testing scripts.
- Test and diagnostic report generation.

## 3. Technology Stack

| Component | Technology |
|---|---|
| Core Language | C |
| Concurrency | POSIX Threads (Pthreads) |
| Synchronization | Mutexes and Semaphores |
| Frontend | React 18 |
| Frontend Language | TypeScript |
| Bundling | esbuild |
| Backend Interface | C HTTP Bridge |
| Compiler | GCC |
| Build System | GNU Make |
| Diagnostics | ThreadSanitizer, Valgrind/Helgrind |
| Environment | Linux / Ubuntu / WSL2 |

## 4. Synchronization Scenarios

The laboratory focuses on practical concurrency problems and synchronization techniques, including:

- **Race Condition:** Demonstrates concurrent access to shared data and compares unsafe and mutex-protected execution.
- **Producer–Consumer Problem:** Explores bounded-buffer synchronization using semaphores and mutexes.
- **Dining Philosophers Problem:** Demonstrates resource contention and synchronization challenges.
- **Readers–Writers Problem:** Explores coordination between concurrent readers and writers.
- **Synchronization Benchmarking:** Compares mutex, semaphore, and spinlock behavior through execution measurements.

Each scenario is designed to make synchronization concepts observable through actual C backend execution.

## 5. System Architecture

Race2Fix follows a lightweight frontend–backend architecture.

```text
             USER
               |
               v
       React Web Interface
               |
               v
        C HTTP Bridge
               |
               v
       C Synchronization Engine
               |
               v
       POSIX Threads / Semaphores
               |
               v
        Execution Results
               |
               v
      Dashboard / Demo / Reports
```

The React frontend communicates with the C HTTP bridge, which executes synchronization experiments and returns structured results. The frontend then presents the results through its interface.

**Backend API**
- `GET /api/health` — Checks bridge availability.
- `POST /api/run?scenario=...` — Executes a synchronization experiment.
- Required request header: `X-Race2Fix: 1`
- Experiment parameters are supplied through the query string.
- Responses contain an exit status and execution log.

Example response:

```json
{
  "exit": 0,
  "log": "..."
}
```

The bridge currently listens on `127.0.0.1:8080`, processes one experiment at a time, and terminates an individual run after 30 seconds.

## 6. Installation and Setup

### Prerequisites

- Linux or Ubuntu on WSL2
- GCC
- GNU Make
- POSIX Threads support
- Valgrind (optional, for Helgrind diagnostics)

Install the essential build tools:

```bash
sudo apt update
sudo apt install build-essential
```

### Clone the Repository

```bash
git clone https://github.com/shahidurshakib/Race2Fix.git
cd Race2Fix
```

### Build the Project

```bash
make
```

### Launch the CLI

```bash
./race2fix
```

## 7. Command-Line Usage

The application supports both interactive and scripted execution.

**Race Condition**

```bash
./race2fix race unsafe 4 250000
./race2fix race safe 4 250000
```

**Producer–Consumer**

```bash
./race2fix pc unsafe 4 250000 8
./race2fix pc safe 4 250000 8
```

General command structure:

```text
./race2fix race unsafe|safe THREADS ITERS [slow]
./race2fix pc unsafe|safe THREADS ITERS BUFFER [slow]
```

### Exit Codes

| Code | Meaning |
|---|---|
| `0` | Execution completed without the targeted bug |
| `1` | Synchronization bug observed |
| `2` | Invalid input |
| `3` | System error |

## 8. Testing and Validation

Race2Fix includes automated testing and diagnostic workflows to evaluate synchronization behavior.

| Command | Purpose |
|---|---|
| `make test` | Executes the automated C test suite |
| `make tsan` | Runs ThreadSanitizer diagnostics |
| `make helgrind` | Runs Helgrind diagnostics |
| `bash scripts/test_bridge.sh` | Tests the HTTP bridge |
| `bash scripts/make_report.sh` | Rebuilds the testing report |

The test suite currently contains 26 tests, executed across 20 runs per test.

**Generated Reports**
- `docs/testing-report.md`
- `docs/test-results.md`
- `docs/tsan-*.txt`

Note: Helgrind has not yet been executed for the current project state. The frontend has also not yet undergone TypeScript type-checking.

To type-check the frontend:

```bash
cd frontend
npm install
npm run typecheck
```

## 9. Running the Web Interface

Build and launch the web application:

```bash
make web
```

Open the following address in your browser:

```text
http://127.0.0.1:8080
```

To test the bridge, open a second terminal while the bridge is running:

```bash
bash scripts/test_bridge.sh
```

The prebuilt frontend bundle is included in `frontend/dist/app.js`. Therefore, Node.js is not required merely to serve the already-built frontend.

The frontend uses esbuild for bundling and does not currently depend on Vite, Tailwind CSS, Lucide, or Recharts.

## 10. Demonstration Guide

The following commands provide a quick demonstration of race conditions and their prevention.

**Unsafe execution:**

```bash
./race2fix race unsafe 4 250000
```

Expected result: 1,000,000 increments, although lost updates may produce a lower final count.

**Safe execution:**

```bash
./race2fix race safe 4 250000
```

Expected result: exactly 1,000,000 increments.

**ThreadSanitizer demonstration:**

```bash
make tsan
less docs/tsan-race-unsafe.txt
```

These demonstrations help illustrate the difference between unsynchronized concurrent access and properly protected shared resources.

## 11. Important Synchronization Notes

- The `empty` semaphore starts at the buffer capacity, representing available slots.
- The `full` semaphore starts at zero, representing available items.
- Semaphore waits should occur before acquiring the mutex in the producer-consumer implementation. Otherwise, a thread may block while holding a mutex required by another thread to make progress.
- The unsafe producer-consumer implementation uses `sched_yield()` to widen the race window.
- A separate statistics mutex protects overflow counters. This additional synchronization can influence execution timing and the visibility of certain race conditions.

### WSL2 Note

If ThreadSanitizer reports an `unexpected memory mapping` error, try running the affected binary with:

```bash
setarch $(uname -m) -R ./race2fix_tsan
```

## 12. Current Project Status and Limitations

The project currently provides:

- Five C synchronization scenarios and CLI support.
- C HTTP bridge.
- React-based Home, Dashboard, Labs, Demo Center, Learn, Tests, and Docs views.
- Recorded backend execution replays.
- Benchmark charts and CSV download.
- Automated test and diagnostic scripts.

The following items remain incomplete or are not currently included:

- Helgrind has not yet been executed for the current project state.
- Frontend TypeScript type-checking is pending.
- Optional bank-transfer demonstration is not included.
- Terminal animation is not implemented.
- The bridge currently supports localhost access only and processes one experiment at a time.

## 13. Project Structure

```text
Race2Fix/
├── backend/
│   └── bridge/
├── docs/
├── frontend/
│   ├── src/
│   └── dist/
├── results/
├── scripts/
├── Makefile
├── README.md
└── .gitignore
```

## 14. Educational Objectives

Race2Fix aims to strengthen practical understanding of:

- Concurrent execution and shared memory.
- Race conditions and critical sections.
- Mutual exclusion and synchronization.
- Semaphore-based coordination.
- Deadlock and resource contention.
- Thread safety and debugging.
- Performance trade-offs between synchronization primitives.

## 15. License and Academic Use

This project is developed as an educational operating systems laboratory demonstrator. It is intended to support academic learning, experimentation, and practical exploration of process synchronization concepts.

---

**Race2Fix — Making Process Synchronization Visible, Interactive, and Understandable.**

Repository: https://github.com/shahidurshakib/Race2Fix
