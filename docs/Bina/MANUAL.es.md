# Metcha Bina - Manual

[English](MANUAL.md)

Dos LFO con curva dibujable, siempre a la vista. 16 HP. Es la versión a mitad de ancho de [Quaterna](../Quaterna/OVERVIEW.md), con las mismas funciones.

## Editar una curva

| Acción | Resultado |
|---|---|
| Arrastrar un punto | Lo mueve. Los extremos solo suben y bajan |
| Arrastrar el círculo pequeño de un tramo | Curva el tramo |
| Doble clic en un hueco | Añade un punto (sin soltar, se puede arrastrar) |
| Doble clic en un punto | Lo borra |
| Doble clic en el círculo pequeño | Deja el tramo recto |
| Mayús + arrastrar | Pinta escalones siguiendo la rejilla |
| Ctrl mientras se arrastra | Ajusta el punto a la rejilla (o lo suelta, si el ajuste está activado) |
| Clic derecho | Menú: tipo de tramo (curva, S o parábola), formas, copiar, voltear... |
| Ctrl+Z | Deshace |

## Cabecera de cada pantalla

Un clic actúa y arrastrar arriba o abajo cambia el valor directamente:

| Zona | Clic | Arrastrar |
|---|---|---|
| Número (1-2) | Activa o desactiva el LFO: en gris, sus salidas dan 0 V | - |
| Velocidad | - | Cambia RATE (Ctrl: ajuste fino) |
| FREE / TRIG / ONE | Modo siguiente | Cambia el modo |
| 0-10V / ±5V | Cambia el rango | Cambia el rango |
| GRID | Menú | Cambia las divisiones |
| SHAPE | Menú de formas | Recorre los presets y tus curvas |

SHAPE contiene ondas, parábolas y curvas, ritmos y escalones. En **My curves** se guarda la curva actual: se escribe un nombre y se pulsa Intro. Estas curvas se guardan en el archivo común `MetchaCurves.json`, en la carpeta de usuario de Rack, y están disponibles en todos los patches de Quaterna y Bina. Los archivos de curvas antiguos se leen por compatibilidad y se conservan intactos.

## Controles de cada LFO

- **RATE**: de 0,0078 a 128 Hz. Con SYNC, de 8 compases a 1/32, con tresillos (T) y puntillos (D).
- **PHASE**: desplaza el punto de lectura.
- **RISE**: entrada gradual tras cada disparo o reset, hasta 10 s.
- **SMOOTH**: redondea esquinas y saltos, hasta 1 s.
- **DEPTH**: cantidad de salida. En negativo invierte la curva.
- **MODE**: FREE (libre), TRIG (vuelve a empezar con cada disparo) y ONE (una pasada por disparo, como una envolvente).
- **SYNC**: usa el reloj en lugar de Hz.

## Conexiones

- **TRIG 1-2**: disparo. En FREE solo reinicia RISE.
- **RATE 1-2 / ALL RATE**: 1 V/octava. Con SYNC, octavas enteras.
- **PHASE 1-2**: 10 V equivalen a un ciclo.
- **RISE 1-2 / SMOOTH 1-2**: 0-10 V, se suman al mando.
- **DEPTH 1-2 / ALL DEPTH**: 0-10 V, multiplican al mando.
- **CLOCK**: un pulso por negra (se cambia en el menú del módulo). Sin cable se usa el tempo interno, 120 BPM por defecto.
- **RESET**: reinicia los dos LFO y la cuenta del reloj.
- **OUT 1-2**, **POLY** (los dos en un cable), **MIX** (la media de los activos) y **END 1-2** (pulso de 1 ms al acabar cada ciclo).

## Menú del módulo

Tema (Pure, Mono, Grid), tipo de pulso de CLOCK, tempo interno y ajuste a la rejilla.

## Herramientas de modulación (2.0.4)

Menú contextual del módulo: Phase spread distribuye los desfases desde LFO 1, con valores personalizados en pasos de 15 grados. Copy rate (incluida la sincronía), Copy shape y Reset phases actúan sobre todos los canales. Global presets guarda o carga ocho memorias locales y permite intercambiar JSON; no incluye cables. En el menú de cada curva, Ping Pong recorre la curva hacia delante y atrás en un ciclo completo; END se dispara al terminar. Smart Randomize varía la altura de los puntos con intensidad ajustable. My curves es común a ambos módulos y conserva los archivos anteriores.
