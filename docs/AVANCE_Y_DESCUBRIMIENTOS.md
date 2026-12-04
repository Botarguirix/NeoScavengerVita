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

## 2b. Mapa negro, golpe de calor y combate «contra el terreno» (04-12): la fecha era NaN

Bug del 30-11 (usuario): mapa casi todo negro, combate sin opciones «contra el terreno». Con su partida en PC:

- **Causa raíz:** `PlayState` hace `objDate = new Date(objStartDate.toString())`. El runtime no leía fechas de texto
  (`Date(String)` daba NaN, con el comentario falso «el juego no parsea fechas de texto») y `toString()` devolvía los
  milisegundos. Con la fecha NaN: la hora del día se queda en noche (luz 0,15 × visión 2 = alcance 0,3: solo se ve el
  hexágono propio, los enemigos no se ven), y la temperatura del aire es NaN, así que en `Creature.Exposure` la
  comparación `NaN < x` es falsa, el núcleo sube 1,16 °F por hora sin tope y salen «Sweating» y «Heat stroke» de noche.
- **Arreglo:** `runtime/as3rt.h`: `Date::toString()` con el formato de Flash y `Date::parse` para leerlo.
- **Comprobado contra la fórmula, calculada aparte en Python:** sept. 6:00 → 71,6 °F (rango esperado 26,6–85,1);
  7:00 → 67,1 °F (rango tras la mezcla 65,3–74,0); núcleo 98,60 → 97,45 °F (esperado 97,45). Tras terminar turno es de
  día y se ven los hexágonos vecinos.
- **Las partidas guardadas con la fecha rota no se recuperan:** guardan las horas jugadas como NaN y al cargarlas la
  fecha vuelve a ser NaN. Hay que empezar partida nueva.
- **Combate sin opciones (segunda causa, independiente):** reproducido en la Vita (Feral Dog) y en PC (Dogman, guion
  `14_turnos_mapa.txt`): par de combate correcto pero 0 movimientos. El enemigo aún no se ve («?», de ahí lo de «contra
  el terreno», que es normal en el original). Los movimientos para un enemigo oculto (Search, esperar, esconderse…) se
  descartaban en `BattleMove.IsAvailable` por `m_vHexTypes.indexOf(param1.tilHex) < 0`: al leer un `vHexTypes` vacío,
  `"".split(",")` deja un elemento (0), y en Flash `Vector.<int>.indexOf(objeto)` convierte el objeto a `int` (NaN → 0),
  así que lo encuentra. El runtime comparaba el objeto tal cual. Arreglo en `Vector::asElem` (`runtime/as3rt.h`): en un
  vector numérico, cualquier argumento se convierte al tipo del vector. Resultado: 5 opciones en el mismo combate.
- **Registro de diagnóstico** (`DIAG` en `tools/as3cpp/as3cpp.py`, sin tocar la lógica ni el azar): líneas `[enc]`
  (encuentro aplicado), `[combate]` (combatientes, pares de combate, opciones generadas y mostradas) y `[temp]`
  (clima y exposición del jugador). Si vuelve a salir un combate sin opciones, el log dice por qué.
- Guiones: `tests/guiones/12_partida_usuario.txt` (CONTINUE con `NEOS_CX=752 NEOS_CY=55`, a 1360×768) y
  `13_combate_inicial.txt` (Melee + Strong, «Prepare to fight it!», a 960×544 con Stretch), `14_turnos_mapa.txt`
  (partida nueva y seis turnos; provoca el combate del Dogman) y en la Vita `tools/vita/probar_fecha.sh`.
- En la Vita las capturas siguen fallando con este juego (`frame_unavailable`); las pruebas se leen del log. Los toques
  usan las coordenadas del arnés de PC a 960×544 con Stretch (NEW GAME en (531,131) si no hay partida guardada).

## 2c. S1: auditoría del runtime contra la semántica de AS3 (04-12)

Prueba nueva: `runtime/tests/test_semantica.cpp` (`tools/as3cpp/run_semantica.sh`), solo el runtime, con valores de la
especificación calculados a mano: 92 comprobaciones, 0 fallos. Arreglado en `runtime/as3rt.h`:

- **`Math.random`** era `std::rand()` sin `srand`: en la Vita **todas las partidas salían iguales** (mismo azar en cada
  arranque) y en Windows `RAND_MAX` = 32767 (solo 32 768 valores). El juego lo usa en 128 sitios (`DM.Rand`, encuentros,
  botín, combate). Ahora: xorshift128+ de 53 bits con `Math::seedRandom`. La Vita siembra con el reloj; el arnés de PC con
  una semilla fija (1) para que los guiones sean reproducibles, o `NEOS_SEED=<n>` / `NEOS_SEED=reloj`.
- **Ordenar con un comparador incoherente podía salirse del vector.** `FlxHexTile::Randomize` devuelve ±1 al azar y se usa
  como comparador de `sort`; con `std::stable_sort` eso es comportamiento indefinido (la inserción sin guarda de libstdc++
  puede leer fuera del vector). Ahora `sortSeguro` (merge sort de abajo arriba) para `Array.sort`, `sortOn` y `Vector.sort`.
- **`Number → String`**: notación fija de ECMA-262 para 1e-6 ≤ |x| < 1e21 (antes, `to_chars` daba «1e-06» o «1e+20»).
  Importa más de lo que parece: el juego ordena con `sortOn("m_fPriority")`, `m_fOrder`, `m_fProbability`… **sin**
  `NUMERIC`, o sea comparando las cadenas, como en Flash («10» antes que «9»).
- **`toFixed`**: el empate exacto sube (2.5 → «3», 1.125 → «1.13»); `printf` redondeaba al par.
- **`Number("…")` y `parseFloat`** ya no aceptan `inf`, `nan` ni flotantes hexadecimales de C; `parseFloat` lee el prefijo
  decimal como AS3 («1e» → 1, «0x10» → 0).

Revisado y correcto: `Math.round` (floor(x+0.5)), conversión a `int`/`uint` (módulo 2³²), `"".split(",")`, `sort` por
defecto como cadenas, `undefined` al final, `Vector.<int>.indexOf`. Pendiente, de poco riesgo (el juego no lo usa o no
llega): objeto == primitivo y objeto + número (AS3 usa ToPrimitive; el runtime da false/NaN), `Date` como número fuera de
`getTime`, `toPrecision`/`toExponential` (0 usos), `sortOn` con varios campos o `CASEINSENSITIVE` (0 usos). **Diferencia
conocida**: `Array.sort` de Flash es un quicksort no estable; con empates el orden puede no coincidir con el original, y
el comparador al azar consume un número distinto de llamadas a `Math.random`.

Comprobado: guiones de PC 13 (Dogman en la instalación) y 14 (combate del Dogman en (21,164), 10 opciones) iguales que
antes; en la Vita (`tools/vita/probar_s1.sh`) partida nueva y cuatro turnos sin errores. El primer clima de la partida
salía siempre 44,8 °F en la Vita; con la semilla nueva salió 73,4 °F (y sin combate en esos turnos: azar real).

### Segunda parte (04-12): objetos, XML, Dictionary, `flash.h`

`test_semantica.cpp` pasa a 128 comprobaciones, 0 fallos. Arreglado:

- **ToPrimitive** (ECMA-262 9.1): `Number(objeto)`, `objeto == valor`, `objeto + valor` y `objeto < valor` convierten el
  objeto con `__toPrimitive` (virtual en `Object`; `Date` con pista numérica da `getTime()`). Antes: `NaN`, `false` y
  `NaN`. Ejemplos que ahora coinciden con AS3: `xml.a == "hola"` es true, `[5] == 5`, `fecha2 - fecha1` en ms,
  `objeto + 5` concatena. `Number(null)` es 0 (antes `NaN` si el null venía tipado como objeto).
- `toString()` de un objeto da `[object NombreClase]` (antes siempre `[object Object]`).
- XML: el texto se recorta (`XML.ignoreWhitespace`, activo por defecto en AS3) y las entidades `&#NNN;` mayores de 127 se
  escriben en UTF-8 (antes «?»). Los XML del juego son ASCII sin entidades ni espacios sobrantes: solo afecta a mods.

Revisado y correcto: `String(null)` → «null», `undefined` → «undefined», `join` deja vacíos null/undefined,
`toString(16)`, `Dictionary` (1 y «1» son la misma clave, objetos por identidad, borrar mientras se recorre). En
`flash.h` lo que no hace nada está justificado: `Graphics.lineTo/moveTo/lineStyle` solo los usan el dibujo de depuración
de Flixel (`visualDebug`) y la pantalla de «ventana sin foco», que en la Vita no salen; `applyFilter`, `merge`,
`threshold`, `paletteMap`, `stopPropagation`, `startDrag`, `gotoAndStop` y `loadBytes` no se usan; `perlinNoise` y
`ApplicationDomain` no se alcanzan. Queda: el orden de recorrido de `Dictionary` y `Object` (aquí, orden de inserción y
alfabético; en Flash, el de su tabla hash) y la igualdad XML == XML por contenido (no se usa).

Comprobado: guiones 13 y 14 en PC idénticos a la primera parte; dos partidas en la Vita sin errores. En una salió un turno
de combate con **0 opciones** tras «Blind Retreat» contra el Dogman: no se pudo repetir (azar con semilla de reloj). Casi
todos los movimientos exigen no tener Fallen/Recovering/Stunned/Distracted (143–146), así que probablemente el ataque del
Dogman dejó al jugador así (en el original también se pasa el turno sin opciones). Para salir de dudas, `[combate] sin
opciones; estados de …` lista ahora las condiciones del jugador cuando no tiene ninguna opción.

## 2d. S2: capturas de la Vita hechas por el propio juego (04-12)

La captura del agente (`screen capture`) falla con este juego: el sistema responde `SCE_DISPLAY_ERROR_NO_PIXEL_DATA`
(`frame_unavailable`). Ahora el juego mira cada 15 fotogramas si existe `ux0:data/neoscavvita/captura.pedir`; si existe,
lee el fotograma recién dibujado con `glReadPixels` (antes de `vglSwapBuffers`), lo guarda como PNG en `capturas/<nombre>.png`
(el nombre es el texto del archivo de petición) y borra la petición. Tarda unos 0,8–1,2 s (sobre todo comprimir el PNG),
así que en ese fotograma hay un tirón: solo para pruebas. `tools/vita/captura.sh <nombre>` lo hace todo desde WSL. La
subida de la petición a veces devuelve error aunque llega, así que el script no se fía del código: espera a ver la captura.
Primera prueba (`probar_captura.sh cap1`): menú, habilidades, despertar, respuesta y mapa, correctos de orientación y color.

**Vita compartida.** La Vita la usa también el port de Rivals of Aether (otra sesión, en otra máquina). Los scripts cargan
`tools/vita/guardia.sh`: cerrojo `flock ~/vita-agent.lock` y `vita_libre`, que no lanza, cierra ni instala si hay abierto
un título que no sea NEOS00001 (`app launch` cerraría el juego del otro). La Vita marca la hora en UTC (aquí UTC−6).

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
