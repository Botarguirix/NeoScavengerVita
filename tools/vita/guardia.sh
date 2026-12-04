#!/usr/bin/env bash
# guardia.sh - la Vita y su agente los comparten varios proyectos: NEO Scavenger y Rivals of Aether (otra sesion, en
# otra maquina; titulos RIVRUN001, RIVLNK001, RIVRTN001 y ux0:data/rivals). El cerrojo solo coordina dentro de este PC;
# entre maquinas lo que protege es vita_libre (app running).
# Se incluye con `source` al principio de cada script de pruebas de NEO (dentro de WSL):
#   1. cerrojo comun ~/vita-agent.lock (flock): una sola secuencia instalar/lanzar/probar/cerrar a la vez;
#      si otro proyecto lo tiene, se espera hasta VITA_ESPERA segundos (600 por defecto) y si no, se sale.
#   2. antes de lanzar, cerrar o instalar: si hay abierto un titulo que no es NEOS00001, no se toca nada
#      (`app launch` cerraria el juego del otro proyecto) y se sale con codigo 3.
# Solo se tocan NEOS00001 y ux0:data/neoscavvita.
NEO_TITULO=NEOS00001
if [ -z "${VITA_CERROJO_TOMADO:-}" ]; then
  exec 9>"$HOME/vita-agent.lock"
  if ! flock -w "${VITA_ESPERA:-600}" 9; then echo "[guardia] la Vita esta ocupada por otro proyecto (cerrojo); no hago nada"; exit 3; fi
  export VITA_CERROJO_TOMADO=1
fi
vita_libre() {  # 0 si no hay abierto ningun titulo ajeno
  local r ajenos
  r=$("$A" app running 2>&1) || { echo "[guardia] no se pudo consultar app running: $(echo "$r" | tail -c 200)"; return 1; }
  ajenos=$(echo "$r" | grep -oE '[A-Z]{4}[0-9]{5}' | sort -u | grep -v "^$NEO_TITULO$" | tr '\n' ' ')
  if [ -n "$ajenos" ]; then echo "[guardia] hay abierto otro titulo ($ajenos): no lanzo, cierro ni instalo"; return 1; fi
  return 0
}
