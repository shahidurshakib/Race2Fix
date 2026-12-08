#!/usr/bin/env bash
# Each test runs RUNS times. Results are written from real executions.
cd "$(dirname "$0")/.." || exit 1
RUNS=${RUNS:-20}; OUT=docs/test-results.md; FAILED=0
printf '# Test results (%s runs each)\n\n| ID | Objective | Configuration | Expected exit | Matching runs | Status |\n|--|--|--|--|--|--|\n' "$RUNS" > $OUT

t() { # id objective expected_exit_regex args...
  local id=$1 name=$2 want=$3 ok=0 rc; shift 3
  for _ in $(seq "$RUNS"); do
    timeout 60 ./race2fix "$@" >/dev/null 2>&1 </dev/null; rc=$?
    [[ $rc =~ ^($want)$ ]] && ok=$((ok+1))
  done
  record "$id" "$name" "$*" "$want" "$ok"
}
record() {
  local s=PASS; [ "$5" -eq "$RUNS" ] || { s=FAIL; FAILED=1; }
  echo "| $1 | $2 | \`$3\` | ${4//|/ or } | $5/$RUNS | $s |" >> $OUT
}

# Unsafe tests accept 0 or 1: a race is non-deterministic, so we never require it.
t T01 "Unsafe counter completes" '0|1' race unsafe 8 100000
t T02 "Safe counter is exact" 0 race safe 8 100000
t T03 "Safe producer-consumer" 0 pc safe 4 2000 8
t T04 "No overflow, 1-slot buffer" 0 pc safe 8 500 1
t T05 "No underflow, large buffer" 0 pc safe 8 500 64
t T06 "Unsafe producer-consumer completes" '0|1' pc unsafe 4 2000 4
t T07 "Reject zero threads" 2 race safe 0 10
t T08 "Reject non-numeric input" 2 race safe abc 10
t T09 "Reject oversized buffer" 2 pc safe 2 10 5000
t T10 "Single-thread boundary" 0 race safe 1 1000
t T11 "Create and join max threads" 0 pc safe 64 100 16

ok=0
for _ in $(seq "$RUNS"); do
  out=$(./race2fix pc safe 4 5 2 slow) && [ -z "$(grep -Ev '^\[[0-9]+\.[0-9]{3}\] (PRODUCER|CONSUMER|RESULT)[^][]*$' <<<"$out")" ] && ok=$((ok+1))
done
record T12 "Log lines never interleave" "pc safe 4 5 2 slow" 0 $ok
ok=0
for _ in $(seq "$RUNS"); do
  printf '9\n1\n1\n0\n2\n100\n0\n' | ./race2fix | grep -q 'actual=200 lost=0' && ok=$((ok+1))
done
record T13 "Menu rejects bad choice, then runs" "piped menu input" 0 $ok

export BENCH_DIR=$(mktemp -d)
t T14 "Naive philosophers deadlock" 1 dining unsafe 1
t T15 "Ordered forks finish" 0 dining safe 200
t T16 "Reader priority starves writer" 1 rw unsafe 8
t T17 "FIFO policy serves writer" 0 rw safe 8
t T18 "Benchmark counts are exact" 0 bench 4 10000 3
t T19 "Reject bad benchmark input" 2 bench 4 0 3
rm -f "$BENCH_DIR"/*; ok=0
for _ in $(seq "$RUNS"); do ./race2fix bench 2 1000 2 >/dev/null; f=$(ls -t "$BENCH_DIR"/*.csv | head -1); [ "$(wc -l < "$f")" -eq 7 ] && ok=$((ok+1)); rm "$f"; done
record T20 "CSV has header and 6 rows" "bench 2 1000 2" 0 $ok
w() { # id objective awk_condition args...
  local id=$1 name=$2 cond=$3 ok=0; shift 3
  for _ in $(seq "$RUNS"); do
    ./race2fix "$@" | grep RESULT | tr " " "\n" | awk -F= "{v[\$1]=\$2} END {exit !($cond)}" && ok=$((ok+1))
  done
  record "$id" "$name" "$*" 0 "$ok"
}
w T21 "One thread never waits" '("blocked" in v) && v["blocked"]==0 && v["total_wait_ms"]==0 && v["acquisitions"]==1000' race safe 1 1000
w T22 "Unsafe counter takes no lock" '("acquisitions" in v) && v["acquisitions"]==0 && v["total_wait_ms"]==0' race unsafe 4 1000
w T23 "Contended mutex wait is measured" 'v["blocked"]>=3 && v["max_wait_ms"]>=90 && v["total_wait_ms"]>=v["max_wait_ms"]' race safe 4 3 slow
w T24 "Buffer waiting is measured" 'v["blocked"]>=1 && v["max_wait_ms"]>=90 && v["total_wait_ms"]>=v["max_wait_ms"]' pc safe 2 2 1 slow
w T25 "PC acquisition count is exact" 'v["acquisitions"]==800' pc safe 2 100 4
ok=0
for _ in $(seq "$RUNS"); do
  out=$(./race2fix pc safe 2 2 1 slow); n() { grep -c "$1" <<<"$out"; }
  [ "$(n "got empty")" = 4 ] && [ "$(n "posting full")" = 4 ] && [ "$(n "got full")" = 4 ] && [ "$(n "unlocking mutex")" = 8 ] && [ "$(n "blocked on")" -ge 1 ] && ok=$((ok+1))
done
record T26 "PC semaphore and mutex events logged" "pc safe 2 2 1 slow" 0 $ok
seen=0
for _ in $(seq "$RUNS"); do ./race2fix race unsafe 8 125000 >/dev/null; [ $? -eq 1 ] && seen=$((seen+1)); done
printf '\nObservation (not pass/fail): lost updates appeared in %s/%s unsafe counter runs.\n' $seen "$RUNS" >> $OUT
cat $OUT; exit $FAILED
