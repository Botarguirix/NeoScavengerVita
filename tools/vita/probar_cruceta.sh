#!/usr/bin/env bash
# Prueba en la Vita (DENTRO de WSL): navegacion con la cruceta en el menu y la pantalla de habilidades, sin tocar la pantalla.
# Uso: probar_cruceta.sh <etiqueta> [segundos_de_carga]
set -u
TAG="$1"; LOAD="${2:-60}"; A=~/wsl-agent.sh; R=/mnt/d/Proyectos/NeoScavengerVita; C=$R/tools/vita/controles; D=ux0:data/neoscavvita
b() { $A input submit $C/$1.json | tail -c 90; echo; sleep "${2:-1.5}"; }
shot() { $A screen capture --output "$R/work/shot_${TAG}_$1.jpg" | tail -c 90; echo; }
$A screen on >/dev/null; $A app launch NEOS00001 >/dev/null; sleep "$LOAD"
echo "== menu"; b tap_UP; b tap_UP; b tap_DOWN; b tap_UP; shot 1_menu
echo "== X";    b boton_X 20; shot 2_tras_X
echo "== habilidades"; b tap_LEFT; b tap_UP; b tap_LEFT; shot 3_nav; b boton_X 3; b tap_RIGHT; b tap_DOWN; b tap_DOWN; b tap_DOWN; shot 4_nav
$A app close NEOS00001 >/dev/null; sleep 3
$A fs move $D/game.log $D/log_$TAG.txt >/dev/null; $A fs download $D/log_$TAG.txt $R/work/log_$TAG.txt >/dev/null
grep -E "\[nav\]|\[mando\]|estado (Play|Menu)State" $R/work/log_$TAG.txt | sed -E 's/.*(estado [A-Za-z]+)$/\1/' | uniq -c | tail -40
