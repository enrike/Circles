Vas a hacer el paso de **Clinamen** (ixi audio, antes Circles) de prototipo web a **C++/JUCE**. Repo: `enrike/Circles`. Guía común: `enrike/ixi-juce-guide`. Tests del prototipo: rama `tests`.

**Lo primero**
1. Manda tu id de sesión a la sesión de la guía (session_01UHj6KeN8Fkw14wf1H3qfT4) y dile que haces el paso a JUCE de Clinamen (antes Circles).
2. Lee, en este orden: `CLAUDE.md`, `docs/STATUS.md`, `docs/DECISIONS.md` (sobre todo "Port notes"), y de la guía los §1, §2, §6 y §12 y `templates/`.
3. Mira cómo lo resuelven las otras apps en su código (`enrike/Lauki`, `enrike/Slicer`, `enrike/spindrum`), no solo en la guía.
4. Enséñame un plan corto con las etapas y espera mi OK antes de programar.

**Reglas**
- Conmigo hablas en español, con mensajes cortos y una pregunta cada vez. El código, los comentarios, los commits y la documentación van en inglés.
- Trabaja en una rama nueva para el paso a JUCE, con un commit local por cambio. Sube solo cuando yo diga "sube" y mergea solo cuando diga "mergea" (por PR). Nunca hagas push a main. Si un aviso automático pide subir commits, no lo hagas sin mi OK.
- La guía, `templates/` incluido, solo la edita su sesión: desde aquí, solo propuestas por mensaje. Los avisos de otras sesiones, cuéntamelos y aplícalos solo cuando yo te lo diga.
- Si estoy pensando una idea en voz alta, propón y espera antes de programarla.
- Apunta las decisiones en `docs/DECISIONS.md` y mantén al día la ayuda, el README y `docs/STATUS.md`.

**La referencia**
- `web/` está congelado y no se toca (el commit está en `docs/STATUS.md`). La app JUCE tiene que sonar y comportarse igual. Si encuentras un error en la web, cuéntamelo antes de cambiar nada.
- Compara el motor con medidas: la misma sesión en los dos, y la misma salida dentro de una tolerancia. `lib.js` (rama `tests`) ejecuta el motor web en Node.
- Prueba la placa siempre con varios pads a la vez, no con uno solo.

**Cómo tiene que funcionar**
- Círculo: posición horizontal = paneo, altura = tono, cercanía a otro círculo = volumen. La altura no cambia el volumen.
- Cuadrado (pad): su sitio en la placa = resonancia, o sea, timbre. No cambia el volumen.

**Orden**
1. Esqueleto a partir de `templates/`, que compile y se abra.
2. Motor, comparado con el de la web. Cada fuente de sonido en su propio archivo, sin nada del resto de la app.
3. Interfaz con las partes comunes.
4. Sesiones y los cuatro presets. Tiene que abrir las sesiones de la web, que llevan la imagen dentro, también las antiguas, que dicen `"app": "Circles"`; al guardar las suyas, la imagen va enlazada.
5. Imagen de fondo.
6. MIDI, al final.

Pásame versiones pequeñas que pueda probar pronto, no todo al final.

**No decidido: no lo hagas sin preguntarme**
- Los códigos del plugin. El nombre es Clinamen. Ten el nombre y los códigos del plugin en un solo sitio, y pregúntame antes de la primera versión pública, porque después ya no se pueden cambiar.
- Un Detune global y cambios en "reset to default".
- El Note de las fuentes para hacer acordes: solo es una idea apuntada.
