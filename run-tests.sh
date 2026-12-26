#!/bin/bash
# Runs all tests on this computer, without a device.
# Usage: ./run-tests.sh            all tests
#        ./run-tests.sh -v         with more output; options are passed on to "pio test"

cd "$(dirname "$0")" || exit 1

PIO="${PIO:-$HOME/.platformio/penv/bin/pio}"
[ -x "$PIO" ] || PIO=$(command -v pio)
if [ -z "$PIO" ]; then
  echo "PlatformIO (pio) not found."
  exit 1
fi

if ! g++ --version > /dev/null 2>&1; then
  echo "No C++ compiler found. On a Mac, install it with: xcode-select --install"
  exit 1
fi

logs=$(mktemp -d) || exit 1
trap 'rm -rf "$logs"' EXIT

# Every project with an [env:native] section has tests. They run at the same time.
projects=()
pids=()
for config in */platformio.ini; do
  grep -q '^\[env:native\]' "$config" || continue
  project=$(dirname "$config")
  "$PIO" test -d "$project" -e native "$@" > "$logs/$project.log" 2>&1 &
  pids+=($!)
  projects+=("$project")
done

failed=""
for i in "${!projects[@]}"; do
  wait "${pids[$i]}" || failed="$failed ${projects[$i]}"
  echo "=== ${projects[$i]}"
  cat "$logs/${projects[$i]}.log"
done

if [ ${#projects[@]} -eq 0 ]; then
  echo "No tests found."
  exit 1
fi

echo
if [ -n "$failed" ]; then
  echo "FAILED:$failed (total time: ${SECONDS} s)"
  exit 1
fi
echo "All tests passed (total time: ${SECONDS} s)"
