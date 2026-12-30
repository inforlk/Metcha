# Metcha Plexa - Manual

[English](MANUAL.md)

Multiefecto estéreo, 28 HP. Seis ranuras en dos caminos que pueden cruzarse. Cada ranura tiene un efecto, cuatro curvas dibujables independientes y una fila del secuenciador.

## Cómo funciona

1. La entrada alimenta dos caminos, **A** y **B**. Cada ranura procesa A, B o los dos.
2. Una ranura está **abierta** mientras suena un paso de su fila o su entrada GATE está alta. Cerrada, deja pasar el sonido sin tocarlo. Delay, reverb y EXT conservan la cola al cerrarse.
3. Cada ranura tiene cuatro **curvas**, una para cada uno de sus tres ajustes y MIX. Pueden modular al mismo tiempo.
4. Al final, el balance mezcla A y B, y **MIX** mezcla el resultado con la entrada sin efectos.

## El ratón en las pantallas

Haz clic en un valor para actuar, o presiónalo y arrastra arriba o abajo para cambiarlo, como en Quaterna y Bina. Con Ctrl el cambio es fino. El botón derecho abre el menú de lo que hay bajo el ratón. Ctrl+Z deshace todo.

### Pantalla ROUTE

| Zona | Clic | Arrastrar arriba/abajo |
|---|---|---|
| Nombre del efecto | Lista de efectos | Efecto siguiente o anterior |
| Número de la ranura | La enciende o apaga | La lleva a A, a los dos caminos o a B |
| Entre dos ranuras | Recto, cruce o mezcla | Lo mismo |
| Deslizador de la derecha | Centra el balance | Arriba A, abajo B |
| Nombres de los mandos | Selecciona la ranura | - |

Arrastra el nombre de un efecto horizontalmente para insertarlo en otra ranura; los efectos intermedios se desplazan. Sus ajustes, camino, curvas, rejilla y fila del secuenciador viajan con él. Los jacks físicos CV/GATE y las uniones conservan su posición. Deshacer y rehacer tratan el movimiento como una sola acción. El arrastre vertical sigue cambiando de efecto.

### Pantalla CURVE

Muestra el destino elegido de la ranura seleccionada. Toca un mando o una ranura para seleccionarla y usa → destino para alternar entre los tres ajustes y MIX. Cada destino conserva su dibujo y DEPTH; los destinos activados siguen modulando al cambiar de vista. Cada tipo de efecto recuerda sus curvas y profundidades al cambiar a otro efecto y volver. Los destinos nuevos empiezan con profundidad cero. La velocidad, el modo y la fase se comparten en la ranura. Todas las curvas se guardan en el patch; los patches anteriores recuperan su curva y profundidad originales.

| Cabecera | Clic | Arrastrar arriba/abajo |
|---|---|---|
| Número | Enciende o apaga la ranura | - |
| Velocidad | Lista | De 8 compases (BARS) a 1/32, con tresillos (T) y puntillos (D); en FREE, de 0,0078 a 64 Hz |
| Modo | Modo siguiente | Lo mismo |
| → destino | Destino siguiente | Lo mismo |
| Tercer ajuste | Lista | Lo cambia (tipo de filtro, modelo de distorsión, brillo...) |
| SHAPE | Menú de formas | Recorre las formas |

Modos: **SYNC** sigue el reloj, **TRIG** reinicia la curva cada vez que se abre la ranura, **ONE** la toca una vez cada vez que se abre, **FREE** va en Hz.

| En la curva | Resultado |
|---|---|
| Arrastrar un punto / un círculo pequeño | Mueve el punto / dobla el tramo |
| Doble clic | Añade o borra un punto |
| Mayús + arrastrar | Pinta escalones en la rejilla |
| Ctrl al arrastrar | Ajusta a la rejilla (o la suelta, si el ajuste está activo) |
| Botón derecho | Tipo de tramo, formas, copiar, voltear, rejilla |

**My curves** guarda la curva actual: escribe un nombre y pulsa Intro. Se guardan en `MetchaPlexa.json`, en la carpeta de usuario de Rack.

### Pantalla STEPS

| Acción | Resultado |
|---|---|
| Clic en un paso | Lo enciende o apaga |
| Arrastrar a los lados | Pinta o borra varios pasos |
| Arrastrar un paso arriba o abajo | Su probabilidad, de 5 en 5% |
| Clic en el número de fila | Selecciona esa ranura |
| Botón derecho en una fila | Rellenar, euclidiano, azar, desplazar, copiar y pegar |

Cabecera: número de pasos (1 a 32), duración del paso (1/4 a 1/32), swing (50 a 75%), **VARY** y **LOCK**. Un clic en VARY crea una variación: cada paso puede invertirse con el porcentaje indicado. Su menú vuelve al patrón original o se queda con la variación. LOCK protege el patrón de las variaciones; también puedes proteger filas sueltas desde su menú.

## Efectos

Los dos primeros ajustes son los mandos superiores de cada ranura. El tercero está en la cabecera de CURVE.

| Efecto | Ajustes |
|---|---|
| FILTER | Corte, resonancia, tipo (LP24, LP12, BP, HP, NOTCH) |
| FORMANT | Vocal (A-E-I-O-U), desplazamiento ±12 semitonos, definición |
| COMB | Afinación, realimentación (positiva o negativa), amortiguación |
| DRIVE | Cantidad, tono, modelo (SOFT, HARD, TUBE, FOLD, DIODE, FUZZ), sobremuestreo 4x |
| CRUSH | Bits, frecuencia de muestreo, jitter |
| PHASER | Frecuencia, realimentación, velocidad |
| CHORUS | Velocidad, profundidad, cantidad de flanger |
| PITCH | Tono en semitonos, tamaño de grano, desafinación |
| DELAY | Tiempo, realimentación, color |
| REVERB | Tamaño, duración, amortiguación |
| STUTTER | Duración, tono ±24 semitonos, caída de las repeticiones |
| AMP | Nivel, panorama, anchura estéreo |
| EXT | Nivel de envío, nivel de retorno, anchura estéreo |

Los tiempos de DELAY y STUTTER son divisiones del reloj, o milisegundos desde el menú de la ranura (**Time in**).

**EXT** envía el sonido de la ranura por SEND y lo sustituye por lo que vuelve por RTN. Cada conector lleva estéreo en un cable de 2 canales (con módulos mono usa un merge/split). Los usa la primera ranura puesta en EXT. Sin nada en RTN, el sonido pasa tal cual.

## Mandos y conectores

- **DEPTH**: cuánto mueve la curva seleccionada su destino. En negativo la invierte; en el centro no hace nada.
- **MIX** (ranura): mezcla de ese efecto.
- **CV**: ±10 V recorren todo el rango. Por defecto mueve el primer ajuste; elige otro en el menú de la ranura.
- **GATE**: abre la ranura mientras está alta, incluso en pasos vacíos.
- **IN L / R**: si solo conectas L, R la copia. L también acepta un cable estéreo de 2 canales.
- **CLOCK**: un pulso por negra (se cambia en el menú del módulo). Sin cable usa el tempo interno, 120 BPM por defecto.
- **RESET**: vuelve al paso 1.
- **VARY**: cada trigger crea una variación nueva.
- **SCENE**: reservada para una versión posterior. Todavía no hace nada.
- **MIX** y su **CV**: mezcla general del módulo.
- **CURVES**: la curva seleccionada de cada una de las seis ranuras en un cable polifónico, 0-10 V.
- **OUT L / R**: salida estéreo.

## Menú del módulo

Nivel de salida, tema (Pure, Mono, Grid), tipo de pulso de CLOCK, tempo interno, ajuste a la rejilla y **Start from a clean chain**, que apaga todas las ranuras y las deja en serie, con todos los pasos activos y sin curva. **Randomize** crea efectos, curvas y patrones nuevos sin tocar el nivel general ni MIX.
