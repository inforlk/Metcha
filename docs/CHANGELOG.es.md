# Metcha - Historial de cambios

[English](../CHANGELOG.md)

## 2.0.4 (private draft)

- Plexa: curvas dibujables y profundidades independientes para los cuatro destinos de cada efecto y ranura; modulación simultánea, guardado en patches y migración de patches anteriores. Arrastra los nombres de los efectos horizontalmente para insertarlos en cualquier posición, moviendo sus ajustes, camino, bancos de curvas y filas del secuenciador, con deshacer/rehacer. Identificadores y panel sin cambios.

- Incorporado Plexa a la colección Metcha: multiefecto estéreo de 28 HP con seis ranuras, dos caminos entrelazados, doce efectos más inserto externo, curvas dibujables y secuenciador de 32 pasos. Se conservan los IDs de controles y temas; adaptado el patch de ejemplo a Metcha/Plexa.

- Gemina: menú de presets reorganizado en ocho apartados numerados, con exploración, categorías alfabéticas, favoritos, recientes, preescucha, selección aleatoria, gestión e INIT. La restauración de fábrica se encuentra en Manage presets; se conservan los datos y el funcionamiento.
- Gemina: FX sustituye la etiqueta ECHO en los tres temas, conservando los identificadores y modos de eco.
- Nuevas reverberaciones Room, Hall y Shimmer con mezcla, tamaño, caída, amortiguación y pre-retardo. Doce sonidos FX de fábrica independientes sin sobrescribir memorias.
- Quaterna/Bina: Phase Spread, copiar velocidad/curva, reiniciar fases, Ping Pong, Smart Randomize con intensidad y cuatro curvas Motion.
- Ocho memorias locales por tipo de módulo, importación/exportación JSON de presets y biblioteca común de curvas con lectura de archivos anteriores.
- CI: omite cambios solo de documentación y utiliza ejecutores macOS de la arquitectura correspondiente; conserva la protección de publicaciones.
- Actualizadas imágenes, manuales y metadatos de patches de ejemplo, sin cambiar los identificadores ni cables.
- Optimizada la búsqueda de segmentos al recorrer curvas hacia atrás y precalculadas las posiciones fijas de la reverberación. La comparación de muestras conserva la salida del candidato.

## 2.0.3

- Unificada la documentación: sustituidas las rayas largas por guiones cortos en todos los manuales y textos relacionados.
- Gemina: nuevos modos ECHO Classic (sonido original), Clean (una repetición) y Ambient (tres retardos) en el menú 12. Clean y Ambient ofrecen realimentación independiente (0–95%), filtrado en la realimentación y colas audibles tras PERC.
- Sincronización opcional con reloj externo en SYNC/TRIG, multiplicadores de 1/4 a 4, retorno al periodo de OSC 2 y límite de ocho segundos.
- Reutilizada la memoria de eco existente por voz, con mezcla y realimentación suavizadas y sin nuevas asignaciones de memoria en el hilo de audio. Los ajustes se guardan en presets y patches; los datos anteriores recuperan Classic y el tiempo de OSC 2.
- Conservados paneles, identificadores de parámetros/entradas/salidas, slugs, datos de fábrica y motores de Quaterna/Bina; compatible con los patches de la 2.0.2.
- Centralizadas las 24 demos WAV originales en carpetas por módulo; actualizados sus enlaces y `make demo` para renderizar los tres módulos.
- Corregidos el enlace al historial de Gemina, las rutas de las herramientas de panel y las referencias a repositorios independientes. Actualizados el título del README, las referencias de versión y los nombres de instaladores.
- Actualizado únicamente el metadato de versión de los patches de ejemplo, conservando controles y conexiones.

## 2.0.2

- Unificados Gemina, Quaterna (cuatro LFO gráficos) y Bina (dos LFO gráficos) en un solo plugin Metcha, con un instalador por plataforma. Conservados motores, temas y los identificadores originales de los controles de cada módulo.
- Añadidos manuales y adaptados los patches de ejemplo de Quaterna y Bina al identificador Metcha. Los patches de las versiones independientes requieren migración; los de Gemina 2.0.2 no cambian.
- Añadidas pruebas de motores, patches y registro conjunto de los tres módulos.
- Ordenado el formato C++ de la interfaz, gestión de presets, intercambio de menús y preferencias; aclarado el bucle de búsqueda y declarados explícitamente los parámetros que no son botones; aclarada la copia limitada de los nombres de ocho caracteres en A/B. Sin cambios en el DSP, los paneles, los presets ni los identificadores de los controles.
- Añadida preescucha reversible de presets: explora con el encoder, confirma con LOAD o cancela pulsando el encoder. STEP y MORPH se pausan durante la preescucha; al guardar el patch se conserva el sonido original si no se ha confirmado.
- Añadidos los ocho últimos presets cargados manualmente por módulo, sin contar STEP automático ni preescuchas no confirmadas.
- Añadida intensidad ajustable de Smart randomize (25/50/75/100%); los valores continuos cambian proporcionalmente y los modos discretos de forma probabilística. Ampliados los bloqueos existentes.
- Protección por memoria contra sobrescritura (SAVE del panel, SAVE del menú, importación de bancos y restauración de fábrica). Metadato de bloqueo opcional compatible con bancos anteriores.
- Añadidas descripciones de los controles en los tooltips de Rack, opcionales en 9 - Display (activadas por defecto y guardadas por módulo en el patch). Al desactivarlas se mantienen los nombres y valores nativos. Sin cambios en los paneles, identificadores ni síntesis.

- Mejorado el LCD contextual con barras de valor, indicador de sonido modificado y pantalla temporal de comparación A/B; se mantienen las formas de onda y los destinos MACRO.
- Añadida selección aleatoria de presets filtrada (fábrica, favoritos, categoría y resultados de búsqueda), sin repetir inmediatamente si hay alternativas.
- Añadidos INIT no destructivo y un inicio explícito de comparación A/B, conservando Undo/Redo. La memoria cargada se identifica aparte de la seleccionada al explorar presets. Estas mejoras no cambian el formato de bancos, el panel ni el DSP.

- Intercambiada la entrada V/OCT 2 con la entrada CV FM 2>1 y su atenuador en los tres temas.
- Intercambiadas las entradas CV MACRO y RATIO junto con sus atenuadores en Pure, Mono y Grid.
- Actualizadas las vistas previas; se mantienen las posiciones de los controles principales y el motor de sonido.
- Renombrados y renumerados controles, entradas CV y LED según el orden del panel; los mapeos explícitos conservan el comportamiento de presets y botones. Regenerado Gemina Basic para 2.0.2 con sus tres instancias, ajustes originales y cables verificados según los IDs actuales. Audio utiliza el dispositivo predeterminado en lugar de un dispositivo ASIO fijo. Los patches anteriores pueden cargar con valores o conexiones incorrectas. Se mantienen los identificadores de plugin y módulo.

## 2.0.1

- Centrados los botones y los indicadores LED de la fila central en Pure, Mono y Grid.
- Renombrada la entrada de disparo a SYNC/TRIG y ajustada la marca del encoder PRESET en los tres temas.
- La animación inicial se reproduce solo al insertar un módulo nuevo; al abrir un patch guardado se muestra directamente la pantalla operativa.
- Selección de bancos de ondas optimizada, conservando los modos de calidad y el comportamiento sonoro.
- La gestión de presets y las operaciones WAV intercambian datos con el motor de audio sin bloquear el procesamiento de muestras; STEP sigue procesando los disparos durante las operaciones del menú.
- Optimizada la caché de afinación sin aproximar el tono; simplificados el índice circular del eco y la operación de bits del modo JOIN INLV.
- Protegida la inicialización de las tablas de ondas de fábrica frente al primer uso concurrente.
- El menú rápido muestra automáticamente la versión real del plugin.
- Actualizados el patch de ejemplo Gemina Basic, las vistas previas de los paneles, el README y los dos manuales.
- Se mantienen los identificadores Metcha (plugin) y Gemina (módulo) para conservar la compatibilidad con los patches de la 2.0.0.

## 2.0.0

- Tres temas minimalistas Pure, Mono y Grid, con LCD e indicadores sincronizados.
- 128 bancos de ondas (1.024 formas), 16 modos JOIN, 96 acordes y hasta 16 canales de polifonía.
- Pantalla contextual con menú numerado, previsualización de ondas, osciloscopio y espectro.
- 256 sonidos de fábrica y 128 memorias de usuario; búsqueda, categorías, favoritos, renombrado e intercambio de bancos.
- FM through-zero, acordes, percusión, eco, vocoder, plegado de onda y modos LFO.
- Aleatorización inteligente con bloqueos, Undo/Redo y comparación A/B.
- Importación y exportación de WAV personalizados y tres modos de calidad de audio.
- Separación de controles y etiquetas mejorada, atenuadores CV a la izquierda de sus jacks, SHAPE 2 sobre AUX y título GEMINA ampliado.
- Identificadores para VCV Library: plugin Metcha, módulo Gemina (los identificadores de patches de desarrollo antiguos no son compatibles).
