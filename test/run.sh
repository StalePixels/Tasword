#!/bin/sh
# Runs one Tasword test in Pinesy: test/NAME.scn with the Lua steps in
# test/NAME.lua, booted from NextZXOS on a clone of the SD image.
#
#   test/run.sh NAME [run.py options]
#
# TW_BUILD picks the build type under test, debug unless set: the
# scenario's build/debug/ path and the link map become that type's.
#
# The SD clone goes under pinesy-images/tasword/ in the folder that holds this
# repo, beside pinesy-harness. The run folder goes under $TW_RUNS (default:
# build/runs). The scenarios name files from $TW_ROOT, this repo. The Lua
# steps write tw: lines to mame.log and the result to result.txt in the run
# folder; the script exits 1 unless result.txt says PASS.
set -e
here=$(cd "$(dirname "$0")" && pwd)
name=$1
shift
root=$(cd "$here/.." && pwd)
zx=$(dirname "$root")
: "${TW_RUNS:=$root/build/runs}"
export TW_RUNS TW_ROOT="$root"
export PINESY_HARNESS_RUNS="$TW_RUNS"
export PINESY_HARNESS_IMAGES="$zx/pinesy-images/tasword"
export PINESY_HARNESS_PROBE="$here/$name.lua"
export TW_TEST="$here"
: "${TW_BUILD:=debug}"
export TW_MAP="$here/../build/$TW_BUILD/tmp/TASWORD.map"
export SDL_VIDEODRIVER=dummy
mkdir -p "$TW_RUNS"
# The settings test's settings file, with the SDK's path length.
[ "$name" = settings ] && python3 "$here/mkcfg.py" "$TW_RUNS/settings.cfg"
scn="$here/$name.scn"
if [ "$TW_BUILD" != debug ]; then
    mkdir -p "$TW_RUNS/scn-$TW_BUILD"
    sed "s|/build/debug/|/build/$TW_BUILD/|" "$scn" > "$TW_RUNS/scn-$TW_BUILD/$name.scn"
    scn="$TW_RUNS/scn-$TW_BUILD/$name.scn"
fi
python3 "$zx/pinesy-harness/run.py" "$scn" "$@" || true
result="$TW_RUNS/$name/latest/result.txt"
if [ -f "$result" ]; then
    cat "$result"
    grep -q '^PASS' "$result"
else
    echo "no result.txt"
    exit 1
fi
