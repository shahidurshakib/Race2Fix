#!/usr/bin/env bash
# Saves raw ThreadSanitizer output. Exit code 66 means TSan reported a problem.
cd "$(dirname "$0")/.." || exit 1
for s in "race unsafe 4 1000" "race safe 4 1000" "pc unsafe 2 100 4" "pc safe 2 100 4" "dining unsafe 1" "dining safe 20" "rw unsafe 4" "rw safe 4"; do
  f=docs/tsan-${s%% *}-$(cut -d' ' -f2 <<<"$s").txt
  ./race2fix_tsan $s > "$f" 2>&1; rc=$?
  echo "$s: exit=$rc warnings=$(grep -c 'WARNING: ThreadSanitizer' "$f") -> $f"
done
