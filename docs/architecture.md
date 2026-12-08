# Architecture and developer notes
React page -> C bridge (`backend/bridge/bridge.c`, localhost) -> `execv` of `race2fix` -> RESULT lines.

- Scenarios: `backend/src/`, one file each; add new ones to `main.c` and the bridge whitelist.
- UI: `frontend/src/main.tsx` (pages), `App.tsx` (labs), `views.tsx` (charts, replay). Rebuild: `bash scripts/build_frontend.sh`.
- Tests: `make test`, `scripts/test_bridge.sh`, `scripts/test_ui.js` (needs Node Playwright).
- GET `/csv?name=` serves results/benchmarks, `/doc?name=` serves docs/.
- Producer-Consumer replay: slow mode logs waiting, blocked, got, locked, unlocking and posting events. Release events are logged before the release, acquisitions after, so semaphore values are derived from log order.
