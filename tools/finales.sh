#!/usr/bin/env bash
# Checks that the end of each World 1 level is triggered. It does NOT check that a level can be played through.
#
# Goal levels: Mario is moved to DX pixels before the flagpole and then walks and jumps into it.
# Bowser Jr: the test calls the stomp on him three times. Bowser: the test presses the bridge switch.
# "FIN OK" means the level reported that it is finished before 1500 frames had passed.
#
# Variables: GODOT (engine program), FIXTURE (ROM). One level at a time.
cd "$(dirname "$0")/.."
G=${GODOT:-/home/claude/guardado/godot/Godot_v4.8-stable_linux.x86_64}
R=${FIXTURE:-/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds}
ok=0; n=0
for c in "A01 1 120" "A02 2 120" "A03 1 40" "A04 1 120" "A05 1 40" "A06 1 120" "A07 3 120" "A07 2 0 jr" "A08 3 0 bowser"; do
  set -- $c; n=$((n+1))
  out=$(JEFE=$4 DX=$3 FIXTURE=$R LEVEL=$1 AREA=$2 FRAMES=1500 timeout 300 "$G" --headless --path . --fixed-fps 60 res://port_tests/finales.tscn 2>&1 | grep -E "^FIN")
  echo "  $1_$2 ${4:-meta}: $out"; [[ "$out" == FIN\ OK* ]] && ok=$((ok+1))
done
echo "== $ok/$n"
