#!/usr/bin/env bash
# S2 (04-12-2026): prueba la captura propia del juego. Instala, abre el menu, captura, empieza partida, captura el
# mapa, cierra y baja el log. Se ejecuta en WSL. Uso: probar_captura.sh <etiqueta>
set -u
A=~/wsl-agent.sh
D=ux0:data/neoscavvita
S=/mnt/d/Proyectos/NeoScavengerVita/tools/vita/probar_fecha.sh
C=/mnt/d/Proyectos/NeoScavengerVita/tools/vita/captura.sh
T="${1:-cap}"
source "$(dirname "$0")/guardia.sh"; vita_libre || exit 3
tap() { $A touch swipe --panel front --from "$1" "$2" --to "$1" "$2" --duration-ms 250 --coordinate-space screenshot --width 960 --height 544 >/dev/null; sleep "${3:-4}"; }
bash "$S" instalar /mnt/d/Proyectos/NeoScavengerVita/build_vita/neoscavgame.vpk || exit 3
$A fs move "$D/save/nsSGv1.sol" "$D/save/nsSGv1_desechada_$T.sol" >/dev/null 2>&1
bash "$S" menu "$T" || exit 3
bash "$C" "${T}_1_menu"
echo "== NEW GAME";    tap 531 131 20; bash "$C" "${T}_2_habilidades"
echo "== habilidades"; tap 112 34 3; tap 185 58 3; tap 480 188 8; tap 480 188 25; bash "$C" "${T}_3_despertar"
echo "== ventana";     tap 95 265 4; tap 480 300 6; bash "$C" "${T}_4_respuesta"
echo "== confirmar";   for i in 1 2 3 4; do tap 755 273 20; done; tap 755 273 25; bash "$C" "${T}_5_mapa"
bash "$S" log "$T"
