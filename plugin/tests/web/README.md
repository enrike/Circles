# The web's engine as the reference of the C++ one

`make-reference.js` runs the engine of `web/index.html` (frozen at 213b879) in Node, through a list of scenes, and saves in `reference/` what was
told to it (`.scene`, text) and what it gave (`.ref`). `clinamen_engine_tests` reads both, does the same with the C++ engine and compares them.

    node plugin/tests/web/make-reference.js

Run it only when a scene is added or changed. It always writes the same bytes: with nothing changed, `git status` shows nothing.
Nothing is compared as exactly equal: JavaScript and C++ round `sin`, `cos` and `pow` in their own way.

# Sessions of the web

`make-sessions.js` runs the page itself in Chromium (Playwright) and writes `reference/sessions.json`: sessions saved by the web and by its versions of
before (from the history of the repository, so it needs a whole clone), and what the frozen web makes of each one when it opens it and saves it again.
`clinamen_plugin_tests` opens the same ones and has to save the same. It always writes the same bytes too.

    node plugin/tests/web/make-sessions.js

The other way round, the web opening what the C++ saves:

    scripts/run-gui-tests.sh <build>/clinamen_plugin_tests <folder>
    node plugin/tests/web/make-sessions.js <folder>/sessions
