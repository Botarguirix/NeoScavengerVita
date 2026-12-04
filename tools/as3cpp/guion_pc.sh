#!/usr/bin/env bash
# S3: ejecuta un guion de tests/guiones en el arnes de PC (960x544, Stretch, semilla fija) y resume el resultado.
#   tools/as3cpp/guion_pc.sh <guion.txt> [semilla]
# Si el guion empieza con "# base: <archivo>", ese archivo va delante (p. ej. 00_base_mapa.txt: partida nueva -> mapa).
# Sin partida guardada al empezar (NEW GAME). Deja el log y las capturas en work/guiones_s3/<nombre>/.
export PATH=/c/msys64/ucrt64/bin:$PATH
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
G="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
NOMBRE="$(basename "$1" .txt)"
OUT="$ROOT/work/guiones_s3/$NOMBRE"
rm -rf "$OUT"; mkdir -p "$OUT"
BASE=$(head -1 "$G" | sed -n 's/^# base: *//p' | tr -d '\r')
{ [ -n "$BASE" ] && cat "$ROOT/tests/guiones/$BASE"; cat "$G"; } > "$OUT/guion_completo.txt"
rm -f "$ROOT/work/gameroot/save/nsSGv1.sol" "$ROOT"/work/guion_*.png
cd "$ROOT/work/gen17"
NEOS_SEED="${2:-1}" NEOS_SCRIPT="$OUT/guion_completo.txt" NEOS_W=960 NEOS_H=544 NEOS_STRETCH=1 NEOS_CX=531 NEOS_CY=131 \
  timeout 1800 ./neoscav_pc.exe ../gameroot 200000 > "$OUT/log.txt" 2>&1
SAL=$?
mv "$ROOT"/work/guion_*.png "$OUT/" 2>/dev/null
echo "== $NOMBRE (semilla ${2:-1}): salida $SAL, capturas $(ls "$OUT"/*.png 2>/dev/null | wc -l)"
grep -E "\[guion\] terminado|excepcion AS3|orden no reconocida|\[crash\]|SEGV|abort" "$OUT/log.txt" | head -8
grep -cE "\[enc\] aplicar" "$OUT/log.txt" | sed 's/^/encuentros: /'
grep -E "\[combate\] nuevo|\[temp\] clima" "$OUT/log.txt" | tail -3
