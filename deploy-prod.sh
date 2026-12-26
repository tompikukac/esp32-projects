#!/bin/bash
# Uploads the production build of Temperature to the connected board, after showing which device it is.
# This is the only way to upload production; a normal upload is always the dev build.
# Usage: ./deploy-prod.sh           finds the USB port itself
#        ./deploy-prod.sh <port>    for example /dev/cu.usbmodem1101

cd "$(dirname "$0")" || exit 1

PIO="${PIO:-$HOME/.platformio/penv/bin/pio}"
PYTHON="${PYTHON:-$HOME/.platformio/penv/bin/python}"
ESPTOOL="${ESPTOOL:-$HOME/.platformio/packages/tool-esptoolpy/esptool.py}"
NODES=Temperature/config/nodes

stop() { echo; echo "Stopped, nothing was uploaded: $1"; exit 1; }

# 1. Find the board
port="$1"
if [ -z "$port" ]; then
  shopt -s nullglob
  ports=(/dev/cu.usbmodem* /dev/cu.usbserial* /dev/cu.wchusbserial*)
  [ ${#ports[@]} -gt 0 ] || stop "no board found. If it is asleep, press reset or plug it in again."
  [ ${#ports[@]} -eq 1 ] || stop "more than one board found, choose one: ./deploy-prod.sh <port>   (${ports[*]})"
  port="${ports[0]}"
fi

# 2. Which device is it?
echo "Reading the device ID on $port ..."
mac=$("$PYTHON" "$ESPTOOL" --port "$port" read_mac 2>/dev/null | sed -n 's/^MAC: *//p' | head -1 | tr -d ':' | tr 'a-f' 'A-F')
[[ "$mac" =~ ^[0-9A-F]{12}$ ]] || stop "cannot read the device ID. Close the serial monitor, press reset and try again."

file="$NODES/$mac.json"
[ -f "$file" ] || stop "device $mac has no config file ($file)."
name=$(sed -n 's/.*"deviceName": *"\([^"]*\)".*/\1/p' "$file")

# 3. The device downloads its config from GitHub. Check that it will get the same files as here.
url=$(sed -n 's/^#define CONFIG_ROOT "\(.*\)"/\1/p' Temperature/src/main.cpp)
[ -n "$url" ] || stop "CONFIG_ROOT not found in Temperature/src/main.cpp."
for f in "$mac.json" default.json; do
  online=$(curl -fsS --max-time 15 "$url$f") || stop "cannot download $url$f. Is it pushed, and is the internet working?"
  [ "$online" = "$(cat "$NODES/$f")" ] || stop "$f on GitHub differs from the one here. Commit and push it. After a push, GitHub can take 5 minutes to show the new version."
done

# 4. Confirm
echo
echo "  Device:  $name ($mac)"
echo "  Build:   PRODUCTION, sends to the real InfluxDB buckets"
echo "  Code:    $(git log -1 --format='%h %s')"
[ -z "$(git status --porcelain -- Temperature Common)" ] || echo "  WARNING: there are changes that are not committed. They will be uploaded too."
echo
read -r -p "Type prod to upload: " answer
[ "$answer" = prod ] || stop "not confirmed."

# 5. Upload
DEPLOY_PROD=yes "$PIO" run -d Temperature -e prod -t upload --upload-port "$port" || { echo; echo "The upload FAILED."; exit 1; }
echo
echo "$name now runs the production build."
