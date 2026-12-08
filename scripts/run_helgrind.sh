#!/usr/bin/env bash
# Runs Helgrind on small workloads and saves the raw output to docs/helgrind-*.txt.
cd "$(dirname "$0")/.." || exit 1
command -v valgrind >/dev/null || { echo "valgrind not found. Install: sudo apt install valgrind" >&2; exit 127; }
make -s race2fix || exit 1 # never use the -fsanitize=thread build with valgrind
broken=0
for s in "race unsafe 2 100" "race safe 2 100" "pc unsafe 2 50 4" "pc safe 2 50 4" \
         "dining unsafe 1" "dining safe 5" "rw unsafe 2" "rw safe 2"; do
  read -r name mode _ <<<"$s"; f=docs/helgrind-$name-$mode.txt
  timeout 120 valgrind --tool=helgrind --error-exitcode=99 --log-file="$f" ./race2fix $s >/dev/null; rc=$?
  # 0 or 1 = program result with no Helgrind errors, 99 = Helgrind reported errors
  case $rc in 0|1|99) ;; *) broken=1 ;; esac
  echo "$s: exit=$rc  $(grep 'ERROR SUMMARY' "$f" | tail -1 | sed 's/^==[0-9]*== //')  -> $f"
done
exit $broken
