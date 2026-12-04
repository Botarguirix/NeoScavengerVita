#!/usr/bin/env bash
# S1 (04-12-2026): instala el VPK, arranca sin partida guardada, juega unos turnos y baja el log. Se ejecuta en WSL.
# Uso: probar_s1.sh <etiqueta>
set -u
A=~/wsl-agent.sh
D=ux0:data/neoscavvita
S=/mnt/d/Proyectos/NeoScavengerVita/tools/vita/probar_fecha.sh
T="${1:-s1}"
source "$(dirname "$0")/guardia.sh"; vita_libre || exit 3
bash "$S" instalar /mnt/d/Proyectos/NeoScavengerVita/build_vita/neoscavgame.vpk || exit 3
$A fs move "$D/save/nsSGv1.sol" "$D/save/nsSGv1_desechada_$T.sol" >/dev/null 2>&1
bash "$S" menu "$T" || exit 3
bash "$S" partida "$T"
bash "$S" log "$T"
