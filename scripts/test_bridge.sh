#!/usr/bin/env bash
# Start `make web` first.
U=http://127.0.0.1:8080; fail=0
check() { local name=$1 want=$2 pat=$3; shift 3
  out=$(curl -s -w ' %{http_code}' "$@")
  if [[ $out == *" $want" ]] && grep -q "$pat" <<<"$out"; then echo "PASS $name"; else echo "FAIL $name: ${out: -200}"; fail=1; fi; }
run() { local name=$1 want=$2 pat=$3 q=$4; check "$name" "$want" "$pat" -X POST -H 'X-Race2Fix: 1' "$U/api/run?$q"; }
check health 200 true $U/api/health
check page 200 root $U/
check bundle 200 . $U/app.js
for i in $(seq 20); do run "safe-race-$i" 200 'lost=0' 'scenario=race&mode=safe&threads=4&iters=10000'; done
run pc 200 'scenario=pc' 'scenario=pc&mode=safe&threads=2&iters=100&buffer=4'
run dining 200 'deadlock=yes' 'scenario=dining&mode=unsafe&iters=1'
run rw 200 'writer_starved=no' 'scenario=rw&mode=safe&threads=8'
run bench 200 'mechanism=spinlock' 'scenario=bench&threads=2&iters=1000&reps=2'
run tsan 200 'WARNING: ThreadSanitizer' 'scenario=race&mode=unsafe&threads=4&iters=1000&tsan=1'
run race-wait 200 total_wait_ms 'scenario=race&mode=safe&threads=4&iters=1000'
run pc-wait 200 mutex_blocked 'scenario=pc&mode=safe&threads=2&iters=100&buffer=1'
f=$(curl -s -X POST -H "X-Race2Fix: 1" "$U/api/run?scenario=bench&threads=2&iters=100&reps=1" | grep -o "bench_[0-9_]*\.csv" | head -1)
check csv-download 200 mechanism,threads "$U/csv?name=$f"
check doc 200 Architecture "$U/doc?name=architecture.md"
check traversal 400 error "$U/doc?name=../Makefile"
run bad-range 400 error\\\|usage 'scenario=race&mode=safe&threads=0&iters=10'
run injection 400 error 'scenario=race&mode=safe&threads=4;ls&iters=10'
run unknown 400 unknown 'scenario=shell'
check no-header 403 header -X POST "$U/api/run?scenario=rw&mode=safe&threads=2"
check bad-host 403 host -H 'Host: evil.test' $U/api/health
check not-found 404 error $U/../etc/passwd
exit $fail
