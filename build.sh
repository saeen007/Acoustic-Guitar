#!/bin/sh
# Builds the firmware package: ./build.sh   (needs fm1-base and JieLi's toolchain, set up as for any fm1-base firmware)
# BASE=/path/to/fm1-base ./build.sh if fm1-base is not in ~/fm1-base
set -e
B=${BASE:-$HOME/fm1-base}; H=$(cd "$(dirname "$0")" && pwd)
[ -f "$B/tools/build.py" ] || { echo "No fm1-base in $B. Run: BASE=/path/to/fm1-base ./build.sh"; exit 1; }
rm -rf "$B/acoustic-guitar"; cp -r "$H/app" "$B/acoustic-guitar"
cd "$B"; python3 tools/build.py acoustic-guitar "$@"
mkdir -p "$H/builds"; find acoustic-guitar/build -name '*.fwsc' -exec cp {} "$H/builds/" \;
echo; ls -l "$H/builds"
