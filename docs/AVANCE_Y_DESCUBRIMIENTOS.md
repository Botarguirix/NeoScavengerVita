# NEO Scavenger Vita — avance y descubrimientos

Actualizado: 30-11-2026. El plan por pasos está en [../ROADMAP.md](../ROADMAP.md). Todas las cifras son de la consola
(CPU 333 MHz, GPU 111 MHz, bus 222 MHz) salvo que diga «PC».

## 1. Estado

| Área | Estado |
|---|---|
| Menú, partida nueva, despertar, mapa, mover, fin de turno | Probado en la Vita con el agente |
| Fotogramas por segundo | 59,9 en menú y mapa; tirones de ~0,24 s cuando pasa el recolector |
| Carga de datos | ~28 s (objetivo ≤ 10 s) |
| Entrada a la partida (NEW GAME) | ~4,4 s (objetivo ≤ 2 s) |
| Guardado | Autoguardado al terminar turno y CONTINUE verificados |
| SAVE & QUIT | Corregido y probado en la Vita el 30-11 (§2) |
| Sonido | Suena el mezclador (1 voz en el log); falta que se confirme de oído |
| Controles | L, R, ○, táctil y sticks probados (zona muerta 37 % izq. y 13 % der., confirmada por el usuario el 30-11; sin confirmar el stick derecho hacia arriba); navegación con cruceta probada en menú y habilidades (`port/game/navegacion.h`); sin verificar: arrastrar con ✕ + cruceta, objetos, mapa, SELECT + cruceta, □, START, dos dedos atrás y menú contextual. Los hexágonos aún no son destinos de salto |
| Sin verificar | Combate, rebuscar, fabricación, comercio, inventario completo, sesiones largas |

## 2. SAVE & QUIT: la pista falsa y la causa real

- **Síntoma:** guardaba la partida (67 KB) y el juego se cerraba al volver al menú.
- **Pista falsa:** los volcados decían `Cannot allocate physical memory` (16 MB). Cambié el margen de la zona de
  píxeles, el `ram_threshold` de vitaGL y el heap (208 → 184 MB) y no cambió nada. Ese texto sale en todos los
  volcados con las mismas cifras: casi seguro viene de las **sondas de memoria del arranque**, que prueban bloques
  hasta que uno cabe. El texto del TTY no es el motivo del cierre.
- **Segundo error mío:** traduje direcciones como si el ejecutable estuviera cargado en `0x81000000`. La consola lo
  **reubica** (base distinta en cada compilación; se lee en la nota `MODULE_INFO`). Por eso salía
  `GUIValues::Initialize`, que no tenía nada que ver.
- **Causa real:** `DATA ABORT` en `eachValue(Vector<BitmapData*>*)` llamado desde `GUIInventoryWound.destroy`
  (SAVE & QUIT → `switchState` → `PlayState.destroy` → `Creature.destroy`). En AS3 `for each` sobre `null` no hace
  nada; nuestro runtime leía el puntero nulo. Arreglo: comprobar `null` en `eachValue`/`eachKey` (`runtime/as3rt.h`).
- **Herramienta:** `python tools/vita/leer_volcado.py <volcado.psp2dmp> build_vita/neoscavgame` da, por hilo, el
  motivo de parada, los registros y la pila de llamadas ya reubicada. Hay que usar **el ELF de la misma compilación**.
- **Prueba automática:** `tools/vita/probar_guardar_salir.sh <etiqueta>` (en WSL).
- **Resultado de la prueba tras el arreglo (30-11, `log_sqf2`):** guardó (74 KB), pasó a `MenuState` sin cerrarse, no
  apareció ningún volcado nuevo (22 antes y 22 después) y después se volvió a entrar en la partida desde el menú, a
  59,9 fps. Una sola pasada. Límites de la prueba: las capturas fallaron (`frame_unavailable`), así que todo sale del
  log; y justo antes del guardado el log registra una pulsación del botón ✕, no un toque del guion.
- Al volver al menú: un fotograma de 1,6 s (1,0 s de lógica del juego + 0,39 s del recolector).

## 3. Descubrimientos técnicos

### Memoria
- Los fotogramas de 5–13 s no eran lógica: al escribir en un bitmap que la cámara tenía pendiente de dibujar, se
  redibujaba por software la cámara entera (~4500 órdenes en 2 s de registro). Arreglo: copia al escribir.
- La copia sin límite daba `bad_alloc`: tiene tope de 4 MB y no se hace sin margen en la zona de píxeles.
- Para saber quién ocupa memoria: desglose `[bitmaps]` en el log y, en PC, cadena de dueños del recolector.
- Ahorros: fondos del título (11 capas de 1360 px), barras *letterbox* (4 sprites de 1360×768 para tapar ~2 px) y
  copia de fotograma de la cámara.
- El juego guarda todas las imágenes en un diccionario para siempre: las del paquete sin modificar se sueltan al pasar
  del 85 % de la zona (20 MB en 1,4 ms) y se releen si hacen falta.
- Recoger basura con la zona llena no libera nada: lo que la llena está vivo.
- Pico del heap de newlib (`mallinfo().arena`): 139–160 MB. Heap reservado: 184 MB.
- La zona de píxeles (96 MB) llegó a llenarse (pico 96,0 MB, con bloques fuera de la zona): vigilar en sesiones largas.
- Imágenes del paquete: 391 MB descomprimidas; 277 MB son las `x2_`.

### Archivos y carga
- `fread` de newlib: 2,9 MB/s; `sceIoRead`: 10,6–13,6 MB/s. Con `sceIoPread` la carga bajó solo de 28,7 a 28,2 s:
  **la E/S no es el cuello**; el perfil apunta a `ResourceLoader.load` (imágenes).
- LZ4: 114–157 MB/s. Reducir las `x2_` en la consola cuesta 6,5 ms por imagen y comprimir DXT5 tarda 33 s: esas
  conversiones deben hacerse en el PC (`mkdatapak`).
- `std::thread` no está habilitado en VitaSDK (`std::system_error`): usar `pthread_create`.

### Rendimiento
- El original declara `nFPS = 60` y Flixel avanza en pasos de 1/60 s: a 30 fps hacía dos pasos por imagen. Presentar
  cada vblank dio 60 fps con 7,4 ms de lógica en el mapa.
- Las cifras `[gpu]` del log suman 2 s: son ~80 cuadros por fotograma, no 4800 como creí al principio.
- Dibujo por lotes: en la prueba sintética la CPU bajó de 20,9 a 3,2 ms con 5000 cuadros; en el juego pesa poco.
- Entrada a la partida: `framePixels` comparte `_pixels` cuando el fotograma es la imagen entera (bitmaps creados
  6081 → 2424). El tiempo bajó de 5,3 a 4,4 s.
- Música en un hilo cargador y re-subidas de texturas limitadas a 3 MB por fotograma (idea de Valdis Story): la
  entrada apenas cambió (4,49 → 4,39 s).

### Recolector (30-11)
- Antes: en cada pasada normal, ~270 ms de marcado y ~130 ms de borrado (~245.000 objetos vivos, ~80.000 muertos),
  cada 40-50 s en partida. La primera pasada: 1351 ms (1160 de borrado).
- Borrado repartido (3 ms por fotograma; completo si falta memoria): primera pasada **321 ms**, normales **325-345 ms**.
  Pico del heap 139,2 -> 140,7 MB; fps medio en partida sin cambios (57,4).
- Quedan ~270 ms de marcado y ~63 ms de compactar la lista (más `preSweep`). Repartir el marcado entre fotogramas exige
  barreras de escritura; marcar en paralelo en varios núcleos, con el juego detenido, no.

- **Marcado en paralelo** (`runtime/gcpar.h`, principal + 2 ayudantes, juego detenido): pasadas normales **215-290 ms**
  (marcado 150-210 ms, antes ~270). 10 pasadas con partida y SAVE & QUIT sin cierres. En PC, 8/8 pasadas marcan lo mismo
  que en un hilo (`NEOS_GCHILOS=2 NEOS_GCCHECK=1`; solo arranque y menú).
- **`thread_local` no sirve en la Vita:** es emulado y, con la biblioteca de hilos "inactiva", todos los hilos comparten
  la variable. La primera versión se cerró en la 1.ª pasada. Cada hilo se reconoce por el tramo de su pila.

### Medir sin engañarse
- El desglose de memoria que añadí se ejecutaba 10 veces durante la carga y la subió de 28 a 33 s.
- El perfilador en la consola no puede reservar memoria ni escribir el log desde el hilo muestreador.
- Una app nueva sin perfil de PSVshell corre la GPU a 41 MHz: sus cifras de dibujo no se comparan con las del juego
  (`port/memtest`, NEOS00002).

## 4. Pruebas automáticas (WSL, vita-agent)

| Guion | Qué hace |
|---|---|
| `tools/vita/deploy_port.sh <vpk> <etiqueta>` | Subir, instalar, lanzar, capturar y bajar el log |
| `tools/vita/probar_partida.sh <etiqueta>` | NEW GAME → mapa → mover → fin de turno |
| `tools/vita/probar_guardar_salir.sh <etiqueta>` | Lo anterior + Main Menu → SAVE & QUIT |
| `tools/vita/probar_memtest.sh <etiqueta>` | VPK de pruebas de memoria y dibujo |

## 5. Siguiente

1. Tirones del recolector (~0,24 s): pasadas más espaciadas o menos objetos vivos.
2. Prueba larga con el agente contando fotogramas perdidos y volcados.
3. Revisar otros accesos a `null` que Flash tolera (combate, comercio, fabricación).
4. Carga (28 s) y entrada a la partida (4,4 s).
5. Controles y pantallas sin verificar; mods; importar partidas del PC.
