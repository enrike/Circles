# The web's engine as the reference of the C++ one

`make-reference.js` runs the engine of `web/index.html` (frozen at 213b879) in Node, through a list of scenes, and saves in `reference/` what was
told to it (`.scene`, text) and what it gave (`.ref`). `clinamen_engine_tests` reads both, does the same with the C++ engine and compares them.

    node plugin/tests/web/make-reference.js

Run it only when a scene is added or changed. It always writes the same bytes: with nothing changed, `git status` shows nothing.
Nothing is compared as exactly equal: JavaScript and C++ round `sin`, `cos` and `pow` in their own way.
