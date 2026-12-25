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

# Every project with an [env:native] section has tests
failed=""
found=no
for config in */platformio.ini; do
  grep -q '^\[env:native\]' "$config" || continue
  found=yes
  project=$(dirname "$config")
  echo "=== $project"
  "$PIO" test -d "$project" -e native "$@" || failed="$failed $project"
done

if [ "$found" = no ]; then
  echo "No tests found."
  exit 1
fi

echo
if [ -n "$failed" ]; then
  echo "FAILED:$failed (total time: ${SECONDS} s)"
  exit 1
fi
echo "All tests passed (total time: ${SECONDS} s)"
