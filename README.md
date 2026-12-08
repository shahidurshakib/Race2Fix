<<<<<<< HEAD
# Race2Fix: Process Synchronization Lab (SyncLab)
A C/POSIX lab showing synchronization bugs and their fixes.

## Status
Working: five C scenarios and CLI, C bridge, Home, Dashboard, Labs, Demo Center (replays of recorded
runs), Learn (short topics), Tests and Docs viewers, benchmark charts and CSV download.
Limits: Helgrind not yet run; frontend not type-checked (run `cd frontend && npm install && npm run typecheck`);
built with esbuild (no Vite, Tailwind, Lucide or Recharts); no optional bank-transfer demo or terminal animation.
Test summary: docs/testing-report.md (rebuild with `bash scripts/make_report.sh`).

## Run (Linux/WSL2: `sudo apt install build-essential`)
    make && ./race2fix          # menu
    make test                   # 26 tests x 20 runs, writes docs/test-results.md
    make tsan                   # writes docs/tsan-*.txt
Scripted: `./race2fix race unsafe|safe THREADS ITERS [slow]`,
`./race2fix pc unsafe|safe THREADS ITERS BUFFER [slow]`.
Exit codes: 0 correct, 1 bug observed, 2 invalid input, 3 system error.

In WSL2, keep the project in your Linux home folder. If TSan reports
"unexpected memory mapping", run the binary through `setarch $(uname -m) -R`.

## Viva demo
    ./race2fix race unsafe 4 250000    # expected 1000000, usually less
    ./race2fix race safe 4 250000      # exactly 1000000
    make tsan && less docs/tsan-race-unsafe.txt

## Viva notes
- `empty` starts at BUFFER (free slots); `full` starts at 0 (items available).
- Wait on the semaphore before the mutex. Otherwise a thread can sleep while holding the
  mutex that the other side needs in order to post: deadlock.
- The unsafe producer-consumer calls `sched_yield()` to widen the race window.
- A separate statistics mutex keeps the overflow totals accurate. It can affect timing,
  and TSan's view of ordering, so it may hide some races.

## Web lab
    make web                      # then open http://127.0.0.1:8080
    bash scripts/test_bridge.sh   # in a second terminal, while the bridge runs
The React/TypeScript sources are in `frontend/src/`; the built `frontend/dist/app.js` is included,
so Node is not needed to run it. It is bundled with esbuild (no Vite or Tailwind yet) and has
not been type-checked.

API: `GET /api/health`; `POST /api/run?scenario=...` with header `X-Race2Fix: 1`. Parameters go in
the query string; the reply is JSON `{"exit":n,"log":"..."}` and the page parses the RESULT lines.
The bridge listens on localhost only, runs one experiment at a time and stops a run after 30 s.
=======
# Race2Fix
Interactive Process Synchronization Lab using C, POSIX Threads and React.
>>>>>>> 3941b3b23861102b89bb0478dff6477e0f2340f5
