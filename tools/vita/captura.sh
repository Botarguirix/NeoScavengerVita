#!/usr/bin/env bash
# captura.sh - captura de pantalla de NEO Scavenger en la Vita, hecha por el propio juego (S2). Se ejecuta en WSL.
#   captura.sh <nombre>    (con el juego abierto) pide la captura, espera a que el juego la guarde y la baja a
#                          work/capturas_vita/<nombre>.png
# Funciona aunque el agente no pueda capturar ("frame_unavailable"): el juego mira cada 15 fotogramas si existe
# ux0:data/neoscavvita/captura.pedir y entonces guarda capturas/<nombre>.png con lo que acaba de dibujar.
# No lanza ni cierra nada: no hace falta el cerrojo de la Vita compartida (solo toca ux0:data/neoscavvita).
set -u
A=~/wsl-agent.sh
D=ux0:data/neoscavvita
OUT=/mnt/d/Proyectos/NeoScavengerVita/work/capturas_vita
N=$(echo "${1:-captura}" | tr -cd 'A-Za-z0-9_-')
mkdir -p "$OUT"
TMP=$(mktemp); printf '%s' "$N" > "$TMP"
pedir() { $A fs upload --yes --overwrite --skip-hash "$TMP" "$D/captura.pedir" >/dev/null 2>&1; }
# La subida a veces devuelve error aunque la peticion llega (prueba del 04-12: 4 de 5 "fallaron" y el juego guardo las
# 5): no se confia en su codigo; se mira si aparece la captura y, si a los 8 s no esta, se vuelve a pedir una vez.
pedir
for i in $(seq 1 20); do
  sleep 1
  [ "$i" = 8 ] && pedir
  if $A fs stat "$D/capturas/$N.png" 2>/dev/null | grep -q '"exists": *true\|"kind": *"file"'; then
    sleep 1   # el juego puede estar terminando de escribir
    $A fs download "$D/capturas/$N.png" "$OUT/$N.png" >/dev/null && { rm -f "$TMP"; echo "$OUT/$N.png"; exit 0; }
  fi
done
rm -f "$TMP"; echo "[captura] el juego no guardo la captura en 20 s (esta abierto NEOS00001?)"; exit 1
