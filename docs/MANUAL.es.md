# Metcha Gemina: Manual - 2.0.4

**Compatibilidad 2.0.2:** Los identificadores de parámetros y entradas se han reordenado. Los patches anteriores pueden restaurar valores o conexiones incorrectas; utiliza Gemina Basic actualizado. El formato de bancos de presets no cambia.


[English](MANUAL.md) · [Volver al README](../README.md)

Metcha Gemina es un oscilador digital doble de wavetables para VCV Rack 2 (28 HP). El
oscilador 1 y el oscilador 2 leen bancos de wavetables, y un **modo join** los une en
MAIN. El oscilador 2 sale también por OSC 2. Alrededor hay FM, inclinación (tilt),
acordes, percusión, eco, vocoder, plegador, una salida de pulsos lógicos y 256 sonidos de fábrica.

## Interfaz y presets

Gemina ofrece tres diseños minimalistas: **Pure** (grafito y blanco), **Mono** (marfil y luz cálida) y **Grid** (oscuro y turquesa). Selecciona el diseño en **8 - Panel Theme** o guárdalo como predeterminado para módulos nuevos. La pantalla y los nueve LEDs adoptan sus colores.

Pulsa el LCD o haz clic derecho para abrir el mismo menú:

1. OSC 1 Wavetable
2. OSC 2 Wavetable
3. JOIN mode
4. Chord type
5. MACRO destinations
6. Presets (búsqueda, categorías, favoritos y gestión)
7. Sound tools (aleatorización, deshacer/rehacer, A/B)
8. Panel Theme
9. Display (texto, osciloscopio, espectro, animación y brillo)
10. Audio quality
11. WAV import / export
12. FX (modo, fuente de tiempo y realimentación)
13. Quick guide

Dispone de 256 sonidos de fábrica y 128 memorias personales (384 en total). Fábrica: 1–64 y 129–320. Usuario: 65–128 y 321–384. Consulta el [catálogo de fábrica](PRESETS.csv). Los sonidos de percusión requieren un pulso en SYNC/TRIG. Busca por nombre, número o categoría; clasifica, renombra, marca favoritos e importa/exporta bancos. Guarda el sonido en la memoria elegida con confirmación.

El menú **6 - Presets** se organiza en ocho apartados numerados: **1 - Browse / Search** (All presets, Factory presets, FX factory sounds, User presets), **2 - Categories** (orden alfabético), **3 - Favorites**, **4 - Recent presets**, **5 - Preview presets**, **6 - Random preset**, **7 - Manage presets** (incluye la restauración de fábrica) y **8 - Initialize sound (INIT)**.

En **6 - Presets → 6 - Random preset**, elige un sonido de fábrica, un favorito o una categoría. Los buscadores también ofrecen **Random matching preset**, que respeta la búsqueda y los filtros activos. Si hay más de una opción, evita cargar inmediatamente el mismo preset. **Initialize sound (INIT)** inicia el sonido por defecto sin sobrescribir memorias, cambiar atenuadores CV ni desconectar cables. Sale del modo preset (STEP y MORPH dejan de actuar hasta volver a activarlo); Undo recupera el sonido anterior.

**Preview presets** (menú 6): selecciona un sonido para preescucharlo y gira el encoder para probar otras memorias. El LCD indica PREVIEW. Pulsa CYCLE / LOAD o elige **Keep previewed sound** para confirmar el sonido (incluidos los ajustes de los knobs principales); pulsa el encoder o elige **Cancel preview - restore sound** para recuperar el sonido anterior, aunque no estuviera guardado. STEP y MORPH se pausan durante la preescucha; otras ediciones del menú o botones cancelan la prueba. Si guardas el patch durante la preescucha se guarda el sonido original, sin interrumpir la reproducción. **Recent presets** muestra las ocho últimas memorias distintas cargadas manualmente (incluidas las preescuchas confirmadas), guardadas en el patch; no incluye STEP ni preescuchas descartadas.

Para proteger una memoria, selecciónala y elige **6 - Presets → 7 - Manage presets → Lock selected preset**. Las memorias bloqueadas muestran [L] en el buscador. Desbloquéalas antes de sobrescribir. SAVE del panel y del menú, la importación de bancos y la restauración de fábrica respetan los bloqueos; puedes seguir cambiando nombre, categoría y favorito. Los bloqueos se guardan en patches y bancos exportados; los bancos antiguos sin el indicador opcional se siguen admitiendo. Exporta el WAV personalizado por separado.

En **7 - Sound tools → Smart randomize → Randomize amount**, elige 25%, 50%, 75% o 100% (por defecto) y después **Generate new sound**. Una intensidad menor desplaza los controles continuos solo parcialmente hacia el objetivo aleatorio y reduce la probabilidad de cambiar modos discretos; se respetan los grupos bloqueados. Pasa el ratón por los controles para consultar sus tooltips nativos de Rack. En **9 - Display → Control tooltips**, activa o desactiva las descripciones ampliadas (activadas por defecto y guardadas por módulo en el patch). Los nombres y valores nativos siguen disponibles según la preferencia de tooltips de Rack.

Asigna la modulación en el menú **5 - MACRO destinations**. Undo/Redo recupera la última modificación rápida; A/B compara dos sonidos temporales (ocho knobs principales y ajustes de sonido, sin incluir cables, atenuadores CV, CV externos ni bancos guardados). Usa **7 - Sound tools → Start new A/B comparison** para capturar el sonido actual como A. Cambia a B, edita y alterna entre ambos. El LCD muestra temporalmente los dos y resalta el activo. Iniciar una nueva comparación sustituye las dos capturas temporales, no el banco. Smart randomize permite bloquear grupos de controles; la afinación está bloqueada por defecto. Guarda una copia de tus patches y bancos antes de instalar.

## 1. Primeros pasos

1. Conecta un CV de 1 V/oct a **V/OCT 1** y **MAIN** a tu mezclador.
2. Gira **SHAPE 1** para recorrer las 8 ondas del banco.
3. Pulsa **TABLE** y gira el encoder para elegir otro banco.
4. Pulsa **JOIN** y gira el encoder para oír cómo el oscilador 2 cambia MAIN.
   Mueve **RATIO** para cambiar la afinación del oscilador 2.

Abre `patches/Gemina Basic.vcv` de la compilación 2.0.4 para tener un ejemplo listo. El módulo Audio utiliza el dispositivo predeterminado de Rack; selecciona tu propio controlador y dispositivo si es necesario.

## 2. Pantalla y encoder

La pantalla muestra el ajuste seleccionado, preset, wavetable o modo JOIN. Al mover un knob aparece su valor y una barra unipolar o bipolar; SHAPE muestra la forma de onda interpolada y MACRO conserva sus destinos. Tras la edición se recupera la vista anterior. Un asterisco indica modificaciones en los ocho knobs de preset o los ajustes del sonido respecto a la memoria cargada (INIT está sin guardar). El CV y los atenuadores no cambian este indicador; explorar otra memoria tampoco cambia el sonido cargado. En modo preset, SELECT indica una memoria aún no cargada. Gira el encoder para cambiar el ajuste y púlsalo para entrar o salir del **modo preset** (luz del color del tema). Pulsa el LCD para abrir el menú numerado.


## 3. Botones de la izquierda

| Botón | Pulsación | Ajuste |
|---|---|---|
| TABLE | 1ª / 2ª | Banco del oscilador 1 (`1:Basic1`) / del oscilador 2 (`2:FM1`) |
| SYNC (+ PULSE) | 1ª / 2ª | Modo de sync / fuente de la salida PULSE |
| AUX | 1 | Qué hace la entrada AUX |
| CYCLE | 1ª / 2ª / 3ª | CYCLE del osc 1 / CYCLE del osc 2 / tipo de acorde |

**Bancos** (32 familias × 4 variantes, todas hechas por este plugin): Basic, Harm,
Formt, PWM, FM, Sync, Fold, Grain, Bits, Chip, Organ, Metal, Reso, Noise, Phase, Vox,
Strng (cuerda frotada), LFO (formas para modulación),
Vintage, Glass, Choir, Brass, Reed, Acid, Drone, Spectral, Digital, Pluck, Organics, Sub, Hybrid y Chaos.

**CYCLE** (1, 2, 4, 8): el oscilador encadena 1, 2, 4 u 8 ondas en un ciclo, así que el
tono baja ese número de veces y el timbre se vuelve una secuencia de ondas.

**Modos de sync**: Sy:Reset (reinicia los dos), Sy:Half (divide las fases a la mitad),
Sy:Rvrse (invierte el sentido), Sy:Wait (toca un ciclo y espera), Sy:Kick (empuja las
fases), Sy:1>2 (el osc 1 reinicia al osc 2), Sy:2>1 (el osc 2 reinicia al osc 1),
Sy:Off. La fuente es el jack SYNC/TRIG, o el oscilador 1 si **SYNC 1** está encendido.

**Fuentes de PULSE**: p1+ (osc 1 positivo), cyc (fin de ciclo del osc 1, por defecto),
p2+, p2-, or, and, xor, bits (bit de glitch).

**AUX**: Aux:Phs (modulación de fase del osc 2), Aux:Join (AUX sustituye al osc 2 en
el join), Aux:Shap (AUX recorre la wavetable del osc 2), Aux:Voc (AUX modula, MAIN
es la portadora).

## 4. Botones de la derecha y MACRO

| Botón | Ajuste | Rango |
|---|---|---|
| JOIN | Cómo se unen los osciladores | solo, mult, low, flip, weav, and, xor, bits, add, sub, max, or, nand, mrph, fold, phas |
| TILT (CHORD DRIVE con acordes) | Realimentación de fase del osc 1 / saturación del acorde | 0–99 |
| FX | Cantidad de eco (99 = congelación en Classic; solo efecto en Clean / Ambient) | 0–99 |
| DETUNE / DECAY | Desafinación de las voces / caída de la percusión | 0–99 |

Pulsa un botón de la derecha para ver su ajuste. Usa **5 - MACRO destinations** en el menú para activar o quitar una ruta. Con MACRO activo la pantalla muestra el valor base y el
desplazamiento de MACRO, por ejemplo `ti:03-00`, y el knob y el CV de MACRO lo suben y bajan.

**Modos join**: *solo* (solo el osc 1), *mult* (multiplicación), *low* (el menor de los
dos), *flip* (mitad positiva del osc 1, negativa del osc 2), *weav* (bits intercalados),
*and*, *xor* (operaciones de bits en 16 bits), *bits* (un patrón de bits que además empuja
las fases).

**Eco (menú 12)** funciona con o sin CHORD. Pulsa FX y gira el encoder PRESET para ajustar la cantidad (0–99), o asigna ECHO a MACRO desde el menú 5.

- **Classic** (predeterminado): comb/resonador y mezcla originales, realimentación ligada a la cantidad de eco y congelación en 99. Los patches anteriores y los presets de fábrica conservan el sonido original.
- **Clean**: una repetición, realimentación independiente (0–95%, 50% por defecto) con filtrado de graves y agudos en la realimentación. En 99 solo suena el efecto, sin congelación.
- **Ambient**: tres retardos a la mitad, tres cuartos y el tiempo completo, con realimentación más oscura para obtener repeticiones más densas. La salida sigue siendo mono por canal polifónico.

En Clean y Ambient, el eco se aplica después del drive de acordes y la envolvente PERC, por lo que las repeticiones pueden continuar tras un golpe de percusión. Cantidad 0 deja pasar el sonido directo; realimentación 0 produce una sola pasada de los retardos seleccionados. Ajusta la realimentación en **12 - FX → Feedback (Clean / Ambient)**.

**Fuente de tiempo**: selecciona **OSC 2 period** (predeterminado, RATIO y V/OCT 2 fijan el retardo, hasta 8 segundos) o un reloj externo en **SYNC/TRIG** (primer canal polifónico). Selecciona Clock x 1/4, x 1/2, x 1, x 2 o x 4. Dos flancos ascendentes separados entre 20 ms y 8 s establecen el periodo; el retardo se limita a 8 s. Si el reloj se desconecta, es inválido o se detiene durante más de tres periodos medidos, se vuelve al periodo del oscilador. Los cambios se suavizan. Para utilizar solo el reloj, selecciona SYNC Off y STEP Off, y desactiva PERC salvo que quieras disparar la percusión. La entrada conserva sus funciones habituales de sincronización, percusión y secuenciación.

El modo, el tiempo y la realimentación se guardan en patches y presets y participan en Undo/Redo, A/B y MORPH. Smart randomize conserva estas tres elecciones.

## 5. Botones de conmutación

| Botón | Luz | Función |
|---|---|---|
| SYNC 1 | color del tema | El osc 1 sincroniza al osc 2 con el modo de sync elegido |
| CHORD | color del tema | El osc 1 pasa a 8 voces con el tipo de acorde; TILT pasa a DRIVE |
| QUANT | color del tema | RATIO salta entre 16 razones: 1/8, 3/16, 1/4, 5/16, 3/8, 1/2, 5/8, 3/4, 1, 5/4, 3/2, 2, 3, 4, 6, 8 |
| LFO | 1 / 2 | Va pasando: LFO en osc 2 → en osc 1 → en los dos → apagado (128 veces más lento) |
| PERC | color del tema | MAIN pasa por una envolvente de caída disparada por SYNC/TRIG |

QUANT solo cuantiza RATIO. V/OCT 2 sigue controlando el segundo oscilador.

## 6. Modo preset

Pulsa el encoder: se enciende la luz de preset y la pantalla muestra la posición del preset.
Gira el encoder para elegir una de las 384 memorias.

- **SAVE**: pulsa, gira el encoder a la derecha hasta `Save?` sí y pulsa otra vez para guardar.
- **LOAD**: carga la posición.
- **MORPH**: MACRO pasa del panel (`Pnl`) al preset elegido (`Prs`).
- **STEP**: pulsa varias veces para modo (apagado, adelante, atrás, ida y vuelta,
  aleatorio, MACRO), primera posición, última y divisor. Cada disparo en SYNC/TRIG avanza preset.

Pulsa el encoder otra vez para volver. Los presets se guardan en el patch. Clic derecho →
*Reset presets to factory* recupera los presets de fábrica no bloqueados y borra las posiciones personales no bloqueadas (exporta antes de usarlo), entre ellos Init, GlassFM, RingBell,
PongBass, XorGrit, Chord7, MinPad, PercKick, SyncLead, Glitch, EchoComb, FoldSaw, TiltFb,
VoxTalk, ChipArp, LFOwob, Cello, StrChord, LFOramp.

## 7. Entradas y salidas

- Entradas de CV (RATIO, FM 2>1, FOLD CV, SHAPE 1, SHAPE 2): 10 V = recorrido completo
  del knob, escalado por el atenuador junto a cada jack. MACRO: ±5 V = recorrido completo.
- FM 1 y AUX: entradas de audio de ±5 V. La luz amarilla de arriba del bloque OUT avisa cuando pasan de 5 V.
- V/OCT 1 / V/OCT 2: 1 V/oct; V/OCT 2 sigue a V/OCT 1 si no está conectada.
- SYNC/TRIG: flanco de subida por encima de unos 0,3 V.
- Entrada FOLD: fuente del plegador, normalizada a MAIN.
- Salidas: MAIN, OSC 2 y FOLD son audio de ±6 V; PULSE es 0 / 5 V.

## 8. Luces

- Luz del color del tema sobre el encoder: modo preset.
- Las dos luces del bloque OUT: pico de entrada y salida de pulsos; en modo LFO siguen a los LFO.
- Luces de los botones de conmutación, como arriba.

## 9. Panel

Gemina tiene tres temas de panel: Pure, Mono y Grid, seleccionables en **8 - Panel Theme**. Por defecto, la pantalla muestra la breve intro de GEMINA (unos 2,6 s) solo al añadir un módulo nuevo. Al abrir un patch guardado muestra directamente la pantalla operativa; cambiar presets o temas no reinicia la intro. Puede desactivarse en **9 - Display → Startup animation**.

## 10. Calidad de audio

Haz clic derecho en el módulo y elige una opción de **Audio quality**. Eco (2×, lineal) es el modo predeterminado, también al abrir patches anteriores. Normal (4×) y Ultra (8×) usan interpolación cúbica y consumen más CPU. El sobremuestreo se aplica a los osciladores, JOIN y FOLD. La calidad se guarda por módulo en el patch. Al subirla pueden cambiar el timbre y la latencia de los filtros. Los bancos se mezclan durante 5 ms al cambiar. Al cargar un preset o cambiar de calidad se aplica una rampa de 2 ms a las salidas de audio, sin alterar PULSE.

## Controles y funciones adicionales

Abre el menú con el botón derecho. OSC 1 bank y OSC 2 bank dan acceso a 128 bancos de ocho ondas. Chords activa uno de 96 acordes. JOIN ofrece 16 modos. ADD y SUB promedian la suma y la diferencia, MAX elige el mayor, OR y NAND combinan bits, MORPH mezcla con MACRO, FOLD pliega la suma y PHASE modula la fase del primer oscilador.

Las cuatro salidas admiten hasta 16 canales. El primer canal de SYNC/TRIG controla la secuencia común. **9 - Display** permite elegir brillo, animación y vista de la primera voz de MAIN. Vuelve a Text para ver los ajustes.

Presets carga sonidos directamente. En una instancia nueva, las memorias 1–64 y 129–320 contienen sonidos de fábrica; 65–128 y 321–384 están disponibles para el usuario. Manage presets permite cambiar el nombre (ocho caracteres ASCII), marcar favoritos e intercambiar bancos JSON. Exporta una copia antes de importar o restablecer las memorias. Smart randomize conserva la afinación y la sincronización.

Wavetables carga un WAV en OSC 1. Selecciona ciclo único o 256, 512, 1024, 2048 o 4096 muestras por forma. Se admiten PCM de 16, 24 o 32 bits y float de 32 bits, mono o estéreo. La tabla Custom compartida por los dos osciladores se guarda en el patch. Cada importación la sustituye. El banco JSON no incluye el WAV. Exporta OSC 1 por separado (ocho formas de 512 muestras, PCM16).

## FX: reverberación (2.0.4)

El menú 12 ofrece Classic, Clean, Ambient, Room, Hall y Shimmer. FX + encoder ajusta la mezcla. Room, Hall y Shimmer permiten ajustar Size, Decay, Damping y Pre-delay (0-200 ms). La reverberación es mono por voz polifónica de MAIN y se aplica después de PERC. En 6 - Presets → 1 - Browse / Search → FX factory sounds hay 12 sonidos FX de fábrica adicionales, sin sobrescribir memorias. Guárdalos en una memoria si lo deseas. Se conservan los campos de eco e identificadores anteriores.
