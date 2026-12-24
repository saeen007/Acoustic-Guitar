#!/usr/bin/env bash
# Builds the firmware with fm1-base and JieLi's toolchain (set up as for any fm1-base firmware).
#   ./build.sh               a test build, into builds/
#   ./build.sh release 1.0   the release package, into releases/; pushed, and published on GitHub (tag v1.0, the notes
#                            from releases/notes-1.0.md); switches the website on if it is off
# Settings (environment): BASE=~/fm1-base  JIELI_TOOLCHAIN=~/.jieli/toolchain  AC79_SDK=~/fw-AC79_AIoT_SDK
set -euo pipefail
B="${BASE:-$HOME/fm1-base}"; H="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"; R=saeen007/Acoustic-Guitar; N=acoustic-guitar
[ -f "$B/tools/build.py" ] || { echo "No fm1-base in $B. Run: BASE=/path/to/fm1-base ./build.sh"; exit 1; }
grep -q 0xB36014 "$B/device/fm1_flash_ok.h" || { echo "This fm1-base is too old for newer FM-1s: git -C $B pull && git -C $B submodule update --init --recursive"; exit 1; }
[ -n "${JIELI_TOOLCHAIN:-}" ] || { [ -d "$HOME/.jieli/toolchain" ] && export JIELI_TOOLCHAIN="$HOME/.jieli/toolchain"; } || true
[ -n "${AC79_SDK:-}" ] || { [ -d "$HOME/fw-AC79_AIoT_SDK" ] && export AC79_SDK="$HOME/fw-AC79_AIoT_SDK"; } || true

make() { rm -rf "$B/$N"; cp -r "$H/app" "$B/$N"; (cd "$B" && python3 tools/build.py "$N" "$@"); }

if [ "${1:-}" != release ]; then
  make "$@"
  mkdir -p "$H/builds"; cp "$B/$N"/build/*.fwsc "$H/builds/"
  echo; ls -l "$H/builds"; exit 0
fi

V="${2:-}"; [ -n "$V" ] || { echo "usage: ./build.sh release 1.0"; exit 1; }
F="$N-$V.fwsc"; NOTES="$H/releases/notes-$V.md"
[ -f "$NOTES" ] || { echo "no $NOTES: write the notes first"; exit 1; }
git -C "$H" pull --ff-only -q
make --release "$V"
[ -f "$B/$N/build/$F" ] || { echo "the build ended without $F"; exit 1; }
cp "$B/$N/build/$F" "$H/releases/"
git -C "$H" add "releases/$F"
git -C "$H" diff --cached --quiet || git -C "$H" commit -qm "Release $V package"
git -C "$H" push -q || { echo "could not push: run 'gh auth login', then this again"; exit 1; }
command -v gh >/dev/null || { echo "no gh here: on GitHub, draft a release with the tag v$V and attach releases/$F"; exit 0; }
if gh release view "v$V" -R "$R" >/dev/null 2>&1; then echo "the release v$V exists already"
else gh release create "v$V" "$H/releases/$F" -R "$R" -t "Acoustic Guitar $V" -F "$NOTES" && echo "released v$V"; fi
gh api "repos/$R/pages" >/dev/null 2>&1 || gh api -X POST "repos/$R/pages" -f 'source[branch]=main' -f 'source[path]=/docs' >/dev/null 2>&1 \
  || echo "switch the website on by hand: the repository's Settings, Pages, branch main, folder /docs"
