Vas a hacer el paso de **Clinamen** (ixi audio, antes Circles) de prototipo web a **C++/JUCE**. Repo: `enrike/Clinamen`. Guía común: `enrike/ixi-juce-guide`. Tests del prototipo: rama `tests`.
Ya hay seis apps de la serie en JUCE: aprovecha su trabajo, pero sin traerte sus errores ni sus restos.

**Lo primero**
1. Manda tu id de sesión a la sesión de la guía (session_01UHj6KeN8Fkw14wf1H3qfT4) y dile que haces el paso a JUCE de Clinamen.
2. Lee `CLAUDE.md`, `docs/STATUS.md` y, de `docs/DECISIONS.md`, "Port notes" y la última versión de cada tema (manda la sección más nueva). De la guía: §1, §2, §4, §6, §10 y §12, y `templates/`.
   `web/index.html` es largo: léelo por partes, cuando toque cada una. El motor está en `<script id="pitchgrid">` y `<script id="worklet">`; lo demás es la interfaz.
3. Enséñame un plan corto y espera mi OK antes de programar.

**Reglas**
- Conmigo hablas en español, con mensajes cortos y una pregunta cada vez. El código, los comentarios, los commits y la documentación van en inglés.
- Trabaja en la rama `juce-port`, desde `main`, con un commit local por cambio. Sube solo cuando yo diga "sube" y mergea solo cuando diga "mergea" (por PR). Nunca hagas push a main. Si un aviso automático pide subir commits, no lo hagas sin mi OK.
- La guía, `templates/` incluido, solo la edita su sesión: desde aquí, solo propuestas por mensaje. Lo que ya está en su `main` tiene mi OK; cualquier otra cosa que pida otra sesión, cuéntamela antes.
- Si estoy pensando una idea en voz alta, propón y espera antes de programarla.
- Apunta las decisiones en `docs/DECISIONS.md` y mantén al día la ayuda, el README y `docs/STATUS.md`.

**Esfuerzo y consumo**
- Antes de empezar cada etapa dime en una línea qué nivel de esfuerzo necesitas y por qué, y espera a que lo cambie. Si a mitad ves que sobra o que falta, dímelo. Los de la tabla son el punto de partida.
- Al acabar cada etapa, deja `docs/STATUS.md` listo para seguir en una **sesión nueva** y dame el texto para abrirla: una etapa por sesión gasta mucho menos que una conversación larga.
- No leas archivos enteros si basta una parte, no repitas pruebas que no han cambiado y no lances subagentes sin preguntarme.

| Etapa | Qué | Esfuerzo |
|---|---|---|
| 0 | Plan e inventario: qué se copia, de dónde y qué se escribe nuevo | medium |
| 1 | Esqueleto: compila, se abre, suena un pad, pasa los tests del plugin y del host | medium |
| 2a | Motor: movimiento, volumen por cercanía, rejilla, Sample, entradas y salidas suaves, limitador | high |
| 2b | Lines, Spectral, Breath, Pluck y Klang, cada una en su archivo | high |
| 2c | La placa | high; xhigh solo si las medidas no cuadran |
| 3a | El campo: pads, círculos, flechas, arena, ratón y menú | high |
| 3b | El panel, la barra de arriba, la ayuda y las tarjetas que se mueven y se pliegan | medium |
| 4 | Sesiones, presets y estado del plugin | high (hilos del host) |
| 5 | Imagen de fondo, SAMPLING y Rec WAV | medium |
| 6 | MIDI: primero lo decidimos | medium |
| 7 | Repaso final: ASan, UBSan, TSan, pluginval, Windows y macOS | high |
| - | Textos, README, capturas y retoques | low |

**Qué se aprovecha, y de dónde**
- **Lo común, siempre de `templates/` de la guía**, nunca de la copia que tiene otra app: el 26 de diciembre las de Lauki, SpinDrum y SHELL no estaban al día. Pasa `check-guide.sh`.
- **La base es SpinDrum** (`main`, 1e6680d o posterior): es la más parecida (objetos con sonido, selección, región, sesiones) y de las más al día. De ella, la estructura: CMake, `PluginProcessor`, `PluginEditor`, `Model`, `TopBar`, `InspectorComponent`, `SampleRecorder` y los tests. No su motor: el tempo, los giros y el Sync con el host no son de Clinamen.
- SHELL y GrainBox, para contrastar: si las tres lo hacen igual, es lo bueno; si no, mira por qué antes de elegir.
- Lauki y StockSynth van por detrás en muchas filas de `SYNC.md`: consúltalas, no copies de ellas. Slicer tiene otra estructura.
- SonicPen (`plugin/Source/dsp/SonicEngine`) es el origen de Lines, Spectral, Breath y Pluck, ya en C++. Copia de ahí lo que necesites: tienes mi permiso, aunque sea un repo privado y este público. Es la base, pero **manda el motor de la web**, que ha cambiado mucho desde entonces: cada fuente tiene que dar lo mismo que en la web. Su interfaz va por detrás de la guía: no la copies. Si la sesión no llega al repo, pídeme acceso.
- Copia de `main`, no de ramas a medio hacer, y apunta en `docs/DECISIONS.md` de qué app y qué commit viene cada archivo.

**Para no traernos errores**
- No copies un archivo sin leerlo entero y entender qué hace cada parte; lo que Clinamen no use, fuera. Copia por piezas, con su test, y un commit por pieza.
- Busca restos de la otra app en lo copiado: nombre, carpetas (`~/Music/...`), `BUNDLE_ID`, `PLUGIN_CODE`, `LV2URI`, parámetros, textos de la ayuda. Un código repetido haría que un DAW confundiera las dos apps.
- Si encuentras un error en otra app, no lo copies ni lo arregles allí: cuéntamelo, y díselo a la sesión de la guía.
- Fallos que ya hemos tenido; compruébalos en lo que copies, con un test cada uno:
  - Tras Esc los atajos dejaban de ir: `grabKeyboardFocus()`, no `unfocusAllComponents()` (sigue en Lauki y StockSynth).
  - Borrar un objeto mientras se recorre la lista de seleccionados: la app se cerraba (SpinDrum).
  - Reconocer una muestra por su puntero: la memoria se reutiliza y confunde dos. Un id único (SHELL).
  - Los números del estado del plugin vuelven como texto y se descartaban sin avisar (SHELL).
  - `setStateInformation` desde el hilo del host: `TimedMessageLock.h`, nunca `callAsync ([this] ...)` sin protección ni un bloqueo sin límite de tiempo.
  - En bypass se oía la entrada; con salida mono se perdía un canal (guía §6).
  - Los menús salían con los colores oscuros de JUCE: `menu.setLookAndFeel (&getLookAndFeel())`.
  - En Linux el selector de archivos no enseñaba `.WAV` en mayúsculas.
  - Repintar en reposo: CPU gastada sin que cambie nada.
  - Propio de Clinamen: un NaN usado como "todavía no" silenció toda la app. En el motor, nunca.

**La referencia**
- `web/` está congelado en **213b879** y no se toca. La app JUCE tiene que sonar y comportarse igual. Si encuentras un error en la web, cuéntamelo antes de cambiar nada.
- Compara el motor con medidas, no a ojo. `lib.js` (rama `tests`) ejecuta el motor web en Node: guarda una vez sus salidas en archivos y que el test de C++ las lea. Mismos estados, bloques y semillas; primero pieza a pieza (una fuente, sin placa) y luego todo junto. Lo que es al azar (Detune, Shimmer, Breath), por nivel y espectro.
- JavaScript cuenta en `double`, menos lo que guarda en un `Float32Array`: respeta el tipo de cada cosa.
- Prueba la placa siempre con varios pads a la vez, y prueba también a 44,1 y 96 kHz y con bloques de tamaños raros: la web solo conoce los de 128.

**Cómo tiene que funcionar**
- Círculo: posición horizontal = paneo, altura = tono, cercanía a otro círculo = volumen. La altura no cambia el volumen.
- Cuadrado (pad): su sitio en la placa = resonancia, o sea, timbre. No cambia el volumen.
- Tiene que abrir las sesiones de la web, que llevan la imagen dentro, también las antiguas, que dicen `"app": "Circles"`; al guardar las suyas, la imagen va enlazada.

Pásame versiones pequeñas que pueda probar pronto: la primera, al acabar la etapa 1, y otra en cada etapa.

**No decidido: no lo hagas sin preguntarme**
- El código del plugin (cuatro letras). Usados: Lauk, Slcr, Spdr, Grbx, Stck, Shel y Snpn. Ten el nombre y los códigos en un solo sitio, y pregúntame antes de la primera versión pública, porque después ya no se pueden cambiar.
- Qué hace el MIDI, un Detune global y cambios en "reset to default".
- El Note de las fuentes para hacer acordes: solo es una idea apuntada.
