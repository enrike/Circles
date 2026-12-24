# Circles — tests and helper scripts

A copy of the working scripts (24 Dec 2026), kept so that they are not lost. They are not tidied up: many are short and have terse names.

- `run.sh` runs the whole suite (28 tests, about 100 s) with Playwright's Chromium and writes `r_<name>.txt`; every line is `[ok]` or `[FAIL]`.
- Paths are fixed: the app in `/home/user/circles/web/index.html`; a few scripts also use `/tmp/claude-0/s/383313038043/scratchpad/`. Change them with `sed`
  if yours are different.
- `lib.js` takes the engine out of the page and runs it in Node, faster than real time.
- `gen.js` has the presets as code and renders them; `mk.js` writes `presets/*.json` and the copy inside the page; `pl.js <1-4>` measures one.
- `shot2.js`, `shot3.js`: the screenshots of the README.
- Newest tests: `pz.js` presets, `im.js` background image, `ar.js` ring of Pluck and Klang, `kq.js` Klang figures, `de.js` Detune, `sy.js` Sync, `fo.js` folding cards.
