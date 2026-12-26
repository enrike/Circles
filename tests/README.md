# Circles — tests and helper scripts

A copy of the working scripts (25 Dec 2026), kept so that they are not lost. They are not tidied up: many are short and have terse names.

- `run.sh` runs the whole suite (37 tests, about 110 s) with Playwright's Chromium and writes `r_<name>.txt`; every line is `[ok]` or `[FAIL]`.
- Paths are fixed: the app in `/home/user/circles/web/index.html`; a few scripts also use `/tmp/claude-0/s/383313038043/scratchpad/`. Change them with `sed`
  if yours are different.
- `lib.js` takes the engine out of the page and runs it in Node, faster than real time.
- `gen.js` has the presets as code and renders them; `mk.js` writes `presets/*.json` and the copy inside the page; `pl.js <1-4>` measures one.
- `shot2.js`, `shot3.js`: the screenshots of the README.
- Newest tests: `pz.js` presets, `im.js` background image, `ar.js` ring of Pluck and Klang, `kq.js` Klang figures, `de.js` Detune, `sy.js` Sync, `fo.js` folding cards.
- 25 Dec: `px.js` sliders, `pg.js` scales, `te.js` / `dk.js` messages and dark field, `gd.js` / `fk.js` the guide's checklist, `th.js` / `tm.js` thin lines, `pr.js` the rules of the plate
  (distance = volume, x = pan, height = pitch only). By hand: `pq.js <source>` one pad, timbre by place; `mv2.js <source>` a group of pads moved together; `vh.js <amount> <source>` level by height.
- Two reference pages that the tests compare with, next to the scripts (from the repo's folder):
  `git show 90f0394:web/index.html > <scripts>/before.html` and `git show d2bfcf1:web/index.html > <scripts>/scales0.html`.
- The plate, by hand: `drag2.js <source, -1 = all> <page> <amount> <size> <ring>` all the squares of 6 moving pads dragged together; `tuned.js <page>` how much of the sound is on its note;
  `gridmsg.js <page>` the grid reaches the engine (Play, Stop, presets, reload).
- `tw.js` throwing and catching circles. By hand: `psq.js <1-4>` how much a preset changes when its squares move; `uneven.js <source> <amount>` one pad, neighbouring places.
- `so.js` Solo.
- `dm.js [an older page]` Damp; with a page from before it, that the middle is the same.
- `sz.js` Size: its ends, the presets inside, sessions saved outside.
- `nr.js` The ring of a circle that changes note: when it comes and when not.
- `five.js [page]` (by hand, 40 s) What 5 px of each slider of PLATE change, with still notes, harmonic by harmonic. The way to judge a control.
- `ln.js` Notes change on their line: the function, the engine and the rings on screen.
- `ns.js` New session and presets, stopped and while it plays: it sounds.
- `sw.js` The engine with pads, sources, grids and ranges changing at random: no NaN, and it still sounds.
- `hd.js` The arrow of the handle points where its circle goes, also after a bounce.
- `rc.js` The slider of Reach: its values are the same, only their place changes.
- `nosel.js` No pad is selected when the app opens, nor after a session, a preset or New session.
- `sq.js` One shape per source, and only one control changes it.
- `rg.js` Region: with no pad selected it says so; with one, its handles work.

`cards.js` (the cards of the panel can be moved), `folds.js` (all of them fold) and `fk.js` as it is now need the branch `card-order`. `by-hand/`: scripts for captures, trials and listening, with paths of the container they were written in; not part of the suite.

`name.js` The app says Clinamen, and what was saved as Circles (sessions, the browser's state) still opens. It needs the branch `card-order`.

`esc.js` Esc never stops the sound: what each press does. `gd.js` and `t5.js` ask for the same. They need the branch `card-order`.

`copy.js` Copy sound and copy all, in the menu and dragging with Shift; stop / play in the menu. It needs the branch `card-order`.

`bar.js` The bar keeps its buttons in narrow windows; Esc does nothing with a control of the panel held.
