#!/bin/sh
# builds the app in the simulator and runs a script: sim.sh SCRIPT OUTDIR (BASE: a clone of fm1-base)
set -e
B=${BASE:-$HOME/fm1-base}; H=$(cd "$(dirname "$0")/.." && pwd)
rm -rf "$B/ag"; cp -r "$H/app" "$B/ag"; cd "$B"
python3 tools/build.py ag --host 2>&1 | grep -E "error|/ag/|ag/(app|guitar|player)" | grep -v "firmware.json\|^host" || true
mkdir -p "$2"; ag/build/host/*_host "$1" "$2"
