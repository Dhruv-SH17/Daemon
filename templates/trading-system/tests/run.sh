#!/bin/sh
# Runs each test of one program in its own process, so that a crash only affects that test.
# Usage: run.sh <test program> [sanitizers it was built with]
failed=0
while IFS="$(printf '\t')" read -r id kind name; do
  # Speed means nothing under a sanitizer, and only the thread sanitizer needs the thread tests to itself.
  if [ -n "$2" ] && [ "$kind" = perf ]; then continue; fi
  if [ "$2" = thread ] && [ "$kind" != thread ]; then continue; fi
  if output=$("$1" --run "$id" 2>&1 </dev/null); then
    echo "ok    $name"
    echo "$output" | sed -n 's/^@@METRIC /      /p'
  else
    echo "FAIL  $name"
    echo "$output" | sed 's/^/      /'
    failed=1
  fi
done <<EOF
$("$1" --list)
EOF
exit $failed
