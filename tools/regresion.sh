#!/usr/bin/env bash
# Checks that the port's animations did not change. It does NOT check that anything matches the original game.
#
# Each case plays fixed inputs in level 1-1 and writes down the names of the animation states (the Animator taken from
# the MMIM mod). The list is compared with port_tests/baseline/, which is this port's own earlier output. So a pass
# means "same animation names in the same order as before". Positions, speeds, physics and enemies are not compared.
# A case also fails on a script error or when it does not reach its end.
# Without MOD_ASSETS there is no Animator and the lists are empty.
#
#   tools/regresion.sh            compare with port_tests/baseline/ (exit code 1 if something differs)
#   tools/regresion.sh --base     write a new baseline from the current state
#   tools/regresion.sh fire leaf  only these cases
#
# Variables: JOBS (cases at the same time, 1 to 8, default 2), GODOT (engine program), FIXTURE (ROM), MOD_ASSETS,
# WII_DIR, OUT (folder for logs).
set -u
cd "$(dirname "$0")/.."
GODOT="${GODOT:-/home/claude/guardado/godot/Godot_v4.8-stable_linux.x86_64}"
export FIXTURE="${FIXTURE:-/mnt/user-data/uploads/0434_-_New_Super_Mario_Bros___USA_.nds}"
export MOD_ASSETS="${MOD_ASSETS:-$( [ -d /home/claude/res/mod_assets ] && echo /home/claude/res/mod_assets || echo /mnt/user-data/uploads/generar_mod_assets/mod_assets)}"
export WII_DIR="${WII_DIR:-/mnt/user-data/uploads/New Super Mario Bros. Wii (USA) (En,Fr,Es) (Rev 2)/Archivos nsmbwii/DATA/files}"
export ANIMLOG=1
OUT="${OUT:-/tmp/regresion}"
BASE=""
CASOS=()
for a in "$@"; do
  if [ "$a" = "--base" ]; then BASE="--base"; else CASOS+=("$a"); fi
done
[ ${#CASOS[@]} -eq 0 ] && CASOS=(small big fire ice leaf shell hammer propeller mini climb carry swim star knock)
JOBS="${JOBS:-2}"
[[ "$JOBS" =~ ^[0-9]+$ ]] && [ "$JOBS" -ge 1 ] || JOBS=2
[ "$JOBS" -gt 8 ] && JOBS=8
mkdir -p "$OUT"
# Caché de clases de Godot (solo la primera vez en un clon nuevo).
[ -f .godot/global_script_class_cache.cfg ] || timeout 300 "$GODOT" --headless --editor --quit --path . >/dev/null 2>&1
t0=$(date +%s)
for c in "${CASOS[@]}"; do
  while [ "$(jobs -rp | wc -l)" -ge "$JOBS" ]; do wait -n; done
  CASO="$c" timeout 120 "$GODOT" --headless --path . --fixed-fps 60 res://port_tests/regresion.tscn > "$OUT/$c.log" 2>&1 &
done
wait
echo "== ${#CASOS[@]} casos en $(( $(date +%s) - t0 )) s (logs en $OUT)"
python3 tools/validar_registro.py || true
python3 tools/catalogo/catalogo.py "$MOD_ASSETS" data/catalogo.json --check > "$OUT/catalogo.log" 2>&1 && echo "catálogo OK" || { echo "CATÁLOGO CON PROBLEMAS:"; grep "^ -" "$OUT/catalogo.log"; }
python3 tools/regresion_cmp.py "$OUT" port_tests/baseline $BASE "${CASOS[@]}"
