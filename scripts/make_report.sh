#!/usr/bin/env bash
# Builds docs/testing-report.md from saved result files only.
cd "$(dirname "$0")/../docs" || exit 1
count() { if [ -f "$2" ]; then echo "| $1 | $(grep -cE "$3" "$2") | $(grep -cE "$4" "$2") |"; else echo "| $1 | NOT RUN | NOT RUN |"; fi; }
{ echo "# Testing report"; echo; echo "| Suite | Passed | Failed |"; echo "|--|--|--|"
  count "C tests (repeated)" test-results.md 'PASS \|' 'FAIL \|'
  count "Bridge / integration" bridge-test-results.txt '^PASS' '^FAIL'
  count "Browser, mobile 390px" browser-test-results.txt '^PASS' '^FAIL'
  count "Browser, desktop 1280px" browser-desktop-results.txt '^PASS' '^FAIL'
  echo; if ls helgrind-*.txt >/dev/null 2>&1; then echo "Helgrind: logs present; read them and record findings in helgrind-report.md."; else echo "Helgrind: **NOT RUN**."; fi
  echo "ThreadSanitizer: raw logs in tsan-*.txt."; echo "Not tested: visual appearance, real phones, WSL2."; echo; cat test-results.md
} > testing-report.md
