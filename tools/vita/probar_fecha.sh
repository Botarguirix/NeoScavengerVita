#!/usr/bin/env bash
# Prueba del arreglo de la fecha (04-12-2026), se ejecuta DENTRO de WSL.
#   probar_fecha.sh instalar <vpk_en_/mnt/d/...>   sube e instala el VPK con nombre unico
#   probar_fecha.sh apartar                         renombra la partida rota (horas NaN) a nsSGv1_rota_3011.sol
#   probar_fecha.sh menu <etiqueta>                 lanza el juego, espera la carga y captura el menu
#   probar_fecha.sh partida <etiqueta>              (con el juego en el menu) NEW GAME -> habilidades -> ventana -> mapa,
#                                                   y varios turnos moviendose; captura cada paso
#   probar_fecha.sh log <etiqueta>                  cierra el juego y descarga el log como log_<etiqueta>.txt
set -u
A=~/wsl-agent.sh
OUT=/mnt/d/Proyectos/NeoScavengerVita/work/bug_mapa
D=ux0:data/neoscavvita
mkdir -p "$OUT"
source "$(dirname "$0")/guardia.sh"   # Vita compartida: cerrojo y no tocar titulos de otros proyectos
tap() { $A touch swipe --panel front --from "$1" "$2" --to "$1" "$2" --duration-ms 250 --coordinate-space screenshot --width 960 --height 544 >/dev/null; sleep "${3:-4}"; }
shot() { $A screen capture --output "$OUT/vita_${TAG}_$1.jpg" >/dev/null; echo "captura $1"; }
case "$1" in
  instalar)
    vita_libre || exit 3
    N="neoscavvita-fecha-$(date +%m%d%H%M).vpk"
    echo "== subir $N"; $A fs upload --yes "$2" "$D/$N" | tail -c 160; echo
    echo "== instalar"; $A app install --yes "$D/$N" --timeout 180 | tail -c 300; echo ;;
  apartar)
    vita_libre || exit 3
    $A fs move "$D/save/nsSGv1.sol" "$D/save/nsSGv1_rota_3011.sol" | tail -c 160; echo ;;
  menu)
    vita_libre || exit 3
    TAG="$2"
    $A app close NEOS00001 >/dev/null 2>&1; sleep 2
    echo "== lanzar"; $A app launch NEOS00001 | tail -c 120; echo
    sleep 70; shot 1_menu ;;
  partida)
    TAG="$2"
    echo "== NEW GAME";         tap 531 131 20; shot 2_habilidades
    echo "== habilidades";      tap 112 34 3; tap 185 58 3; tap 480 188 8; tap 480 188 25; shot 3_despertar
    echo "== ventana";          tap 95 265 4; tap 480 300 6; shot 4_respuesta
    echo "== confirmar";        tap 755 273 20; tap 755 273 20; tap 755 273 20; tap 755 273 20; tap 755 273 25; shot 5_mapa
    echo "== turno 1";          tap 680 190 12; tap 920 15 25; shot 6_turno1
    # En la partida de prueba sale aqui el combate (Dogman o Feral Dog, sin verlo): coger la primera carta y confirmar
    echo "== combate";          tap 95 247 4; tap 480 300 6; tap 755 273 15; tap 755 273 15; tap 755 273 15; shot 7_combate
    for t in 2 3 4; do
      echo "== turno $t";       tap 680 190 12; tap 920 15 25; shot "6_turno$t"
    done ;;
  log)
    TAG="$2"
    $A app close NEOS00001 | tail -c 120; echo
    sleep 3
    $A fs move "$D/game.log" "$D/log_$TAG.txt" | tail -c 100; echo
    $A fs download "$D/log_$TAG.txt" "$OUT/log_$TAG.txt" | tail -c 140; echo ;;
esac
