// Clinamen — runs the engine of web/index.html (frozen at 213b879) in Node and saves what it gives, for the C++ tests to
// compare with. Usage: node plugin/tests/web/make-reference.js      (writes plugin/tests/web/reference/)
// SPDX-License-Identifier: GPL-3.0-or-later
//
// Run it again only when a scene is added or changed: the web's engine does not change, and the same scene gives the same bytes.
// From `lib.js` of the branch `tests`. What it writes:
//   <scene>.scene   text: what is told to the engine and at which block, one order per line; the C++ test reads the same file
//   <scene>.ref     float32 little endian: of one block in every `keep`, the output (2 x 128) and the state of each pad (STATE)
//   sounds.ref (float32), grid.ref (float64)      pieces on their own, see below
'use strict';
const fs = require('fs'), path = require('path');
const out = path.join(__dirname, 'reference');
const html = fs.readFileSync(path.join(__dirname, '../../../web/index.html'), 'utf8').replace(/\r\n/g, '\n');
const script = id => html.match(new RegExp('<script[^>]*id="' + id + '"[^>]*>([\\s\\S]*?)</script>'))[1];
const engineAt = sr => new Function('sampleRate', 'AudioWorkletProcessor', 'registerProcessor',
  script('pitchgrid') + script('worklet') + ';return { CirclesProcessor, Limiter, travelPitch, SCALES };')(sr, class { constructor () { this.port = { postMessage () {} }; } }, () => {});
const sounds = new Function(html.match(/function builtInSounds \(\) \{[\s\S]*?\n\}/)[0] + ';return builtInSounds();')();

const BLOCK = 128;
const STATE = ['active', 'dying', 'x', 'y', 'sx', 'sy', 'line', 'd', 'prox', 'pg', 'env', 'pos', 'dr', 'starts'];
const BOOLS = ['active', 'reverse', 'loopXfade', 'muted', 'bounce', 'freeze', 'playing'];
const DEFAULT_VOL = Math.pow(10, -1.4 / 20);

// The scenes choose at random, always the same.
function random (seed) {
  const next = () => { seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0; return (seed >>> 8) / 16777216; };
  return { u: (a = 0, b = 1) => a + (b - a) * next(), i: n => Math.floor(next() * n), yes: p => next() < p };
}
const save = (name, values, Type = Float32Array) => fs.writeFileSync(path.join(out, name), Buffer.from(Type.from(values).buffer));

// ---------------------------------------------------------------- the scenes
// A scene is a list of orders, [block, what, ...]: pad <slot> <fields>, params <fields>, set <key> <value>, sample <id> <number of the sound>, unsample <id>.
class Scene {
  constructor (name, { sr = 48000, blocks, keep = 1, pads }) { Object.assign(this, { name, sr, blocks, keep, pads, orders: [] }); }
  at (block, what, ...rest) { this.orders.push([block, what, ...rest]); return this; }
  begin (sampleIds = [1, 2, 3, 4, 5, 6]) { for (const id of sampleIds) this.at(0, 'sample', id, id - 1); return this.at(0, 'set', 'playing', true); }
  text () {
    const n = v => typeof v === 'boolean' ? +v : v, fields = f => Object.entries(f).map(([k, v]) => k + ' ' + n(v)).join(' ');
    return [`rate ${this.sr}`, `blocks ${this.blocks}`, `keep ${this.keep}`, `pads ${this.pads}`,
            ...this.orders.map(([b, what, ...r]) => [b, what, ...r.map(v => typeof v === 'object' ? fields(v) : n(v))].join(' '))].join('\n') + '\n';
  }
  run () {
    const p = new (engineAt(this.sr).CirclesProcessor)(), L = new Float32Array(BLOCK), R = new Float32Array(BLOCK), kept = [];
    let next = 0, peak = 0, sum = 0;
    this.orders.sort((a, b) => a[0] - b[0]);           // stable: the order within a block stays
    for (let b = 0; b < this.blocks; b++) {
      for (; next < this.orders.length && this.orders[next][0] === b; next++) {
        const [, what, a, f] = this.orders[next];
        if (what === 'pad') p.message({ type: 'pad', i: a, f: { ...f } });
        else if (what === 'params') p.message({ type: 'params', p: a });
        else if (what === 'set') p.message({ type: 'set', key: a, value: f });
        else if (what === 'sample') p.message({ type: 'sample', id: a, data: sounds[f].data, sr: sounds[f].sr });
        else if (what === 'unsample') p.message({ type: 'unsample', id: a });
        else throw new Error(what);
      }
      p.e.process(L, R, BLOCK);
      for (const v of L) { peak = Math.max(peak, Math.abs(v)); sum += v * v; }
      if (b % this.keep) continue;
      kept.push(...L, ...R);
      for (let k = 0; k < this.pads; k++) for (const s of STATE) kept.push(+p.e.pads[k][s]);
    }
    if (kept.some(v => !Number.isFinite(v))) throw new Error(this.name + ': not finite');
    const db = x => (20 * Math.log10(Math.max(1e-9, x))).toFixed(1);
    console.log(this.name.padEnd(16), String(this.sr).padStart(6), 'Hz', (this.blocks * BLOCK / this.sr).toFixed(1).padStart(5), 's  peak', db(peak), ' rms', db(Math.sqrt(sum / this.blocks / BLOCK)),
      ' ', (kept.length * 4 / 1024).toFixed(0), 'KB');
    return kept;
  }
}
const pad = (x, y, f = {}) => ({ active: true, held: 0, hx: x, hy: y, ha: 0, hm: 0, x, y, sx: 1, sy: 1, sample: 1, t0: 0, t1: 1, reverse: false, loopXfade: false, muted: false,
                                 vol: DEFAULT_VOL, detune: 0, ...f });
const scenes = [];
const scene = (name, opt) => { const s = new Scene(name, opt); scenes.push(s); return s; };

// Two pads side by side, still: Play, Stop and Play again.
scene('still', { blocks: 120, pads: 2 }).begin()
  .at(0, 'pad', 0, pad(.48, .47, { sample: 1 })).at(0, 'pad', 1, pad(.53, .52, { sample: 2 }))
  .at(60, 'set', 'playing', false).at(85, 'set', 'playing', true);

// Motion: every direction and speed, round the edges or bouncing, Freeze, another shape of the field.
for (const bounce of [false, true]) {
  const r = random(bounce ? 11 : 5), s = scene(bounce ? 'motion-bounce' : 'motion-wrap', { blocks: 3000, keep: 24, pads: 8 }).begin();
  s.at(0, 'set', 'bounce', bounce).at(0, 'params', { speed: 3, reach: 260 });
  for (let k = 0; k < 8; k++) { const x = r.u(), y = r.u(); s.at(0, 'pad', k, pad(r.u(), r.u(), { x, y, ha: r.u(-Math.PI, Math.PI), hm: r.u(10, 80), sample: 1 + k % 6 })); }
  s.at(700, 'set', 'aspect', 1.7).at(1100, 'set', 'freeze', true).at(1300, 'set', 'freeze', false).at(1500, 'params', { speed: .7 }).at(1600, 'pad', 2, { ha: 1.2, hm: 70 })
   .at(1900, 'set', 'bounce', !bounce).at(2200, 'params', { speed: 4, reach: 90 }).at(2600, 'set', 'bounce', bounce);
}

// A circle carried by hand, let go, and thrown.
{
  const s = scene('held', { blocks: 500, keep: 4, pads: 3 }).begin().at(0, 'params', { reach: 300 });
  s.at(0, 'pad', 0, pad(.3, .5, { ha: .4, hm: 40 })).at(0, 'pad', 1, pad(.6, .45, { sample: 4 })).at(0, 'pad', 2, pad(.5, .7, { sample: 6, ha: 2, hm: 20 }));
  for (let i = 0; i < 40; i++) s.at(60 + i * 5, 'pad', 0, { held: 1, tx: .3 + .009 * i, ty: .5 - .2 * Math.sin(i / 7) });
  s.at(262, 'pad', 0, { held: 2 }).at(300, 'pad', 0, { ha: -.7, hm: 80 });
}

// The four grids, with the scales, the range and the step changing while the circles go up and down.
{
  const r = random(21), s = scene('grids', { blocks: 4000, keep: 20, pads: 6 }).begin().at(0, 'params', { speed: 2, reach: 500 });
  for (let k = 0; k < 6; k++) s.at(0, 'pad', k, pad(.1 + .15 * k, r.u(), { ha: r.u(-2, 2), hm: r.u(25, 80), sample: 1 + k }));
  for (let i = 0; i < 25; i++) {
    const lo = -r.i(37), hi = r.i(37);
    s.at(i * 160, 'params', { grid: i % 5 === 0 ? 0 : 1 + i % 3, scale: r.i(16), centsStep: r.yes(.5) ? 10 : 50, ...(i > 4 ? { pitchMin: lo, pitchMax: hi } : {}) });
  }
}

// Sample: regions, Reverse, the crossfade of the loop, far pitches.
{
  const r = random(8), s = scene('sample', { blocks: 1500, keep: 10, pads: 12 }).begin().at(0, 'params', { reach: 400, pitchMin: -36, pitchMax: 36 });
  for (let k = 0; k < 12; k++) {
    const t0 = r.u(0, .95), t1 = Math.min(1, t0 + [.011, .03, .2, 1][k % 4]);
    s.at(0, 'pad', k, pad(.1 + .07 * k, .05 + .08 * ((k * 5) % 12), { sample: 1 + k % 6, t0, t1, reverse: k % 2 === 1, loopXfade: k % 3 !== 0 }));
  }
}

// Detune: another pitch at every loop, never taken back by the grid.
{
  const s = scene('detune', { blocks: 1500, keep: 10, pads: 4 }).begin().at(0, 'params', { reach: 400, grid: 2, scale: 1 });
  for (let k = 0; k < 4; k++) s.at(0, 'pad', k, pad(.3 + .1 * k, .3 + .1 * k, { sample: 1 + k, t0: .1 * k, t1: .1 * k + .04, reverse: k === 2, loopXfade: k === 3, detune: 25 * (k + 1) }));
}

// In and out softly: added, removed, another one in the same place, another sample, Reverse, region, Mute. Every block is kept.
{
  const s = scene('soft', { blocks: 330, pads: 5 }).begin().at(0, 'params', { reach: 600 });
  s.at(0, 'pad', 0, pad(.45, .45)).at(0, 'pad', 1, pad(.55, .55, { sample: 6 }));
  s.at(20, 'pad', 2, pad(.5, .3, { sample: 4 }));                                   // a new one, growing
  s.at(40, 'pad', 0, { sample: 3 }).at(41, 'pad', 0, { sample: 5, vol: .5 });          // twice before the first change has come
  s.at(60, 'pad', 1, { reverse: true }).at(75, 'pad', 1, { t0: .5, t1: .52 }).at(90, 'pad', 1, { t0: .505 }).at(90, 'pad', 1, { loopXfade: true });
  s.at(110, 'pad', 2, { active: false }).at(112, 'pad', 2, pad(.55, .35, { sample: 2 })).at(113, 'pad', 2, { vol: .4 });      // removed, and a new one in its place
  s.at(150, 'pad', 0, { muted: true }).at(190, 'pad', 0, { muted: false });
  s.at(200, 'pad', 1, { active: false }).at(202, 'pad', 1, pad(.4, .5)).at(203, 'pad', 1, { active: false });                  // and removed before it came
  s.at(215, 'pad', 0, { sample: 1 }).at(216, 'pad', 0, { active: false });                                                  // removed while a change waited
  s.at(230, 'pad', 3, pad(.5, .5, { sample: 4 })).at(230, 'pad', 4, pad(.52, .5, { sample: 2 })).at(250, 'pad', 3, { sample: 6 }).at(250, 'unsample', 4);      // out of the library, still sounding
  s.at(280, 'pad', 4, { ha: 1, hm: 50 }).at(280, 'pad', 3, { reverse: true, t0: .3 }).at(300, 'set', 'playing', false);
}

// Many pads at once, over the limiter, and Stop while it holds the level down.
{
  const r = random(3), s = scene('loud', { blocks: 900, keep: 6, pads: 32 }).begin().at(0, 'params', { reach: 600, vol: 1 });
  for (let k = 0; k < 32; k++) s.at(0, 'pad', k, pad(r.u(.3, .7), r.u(.3, .7), { sample: 1 + k % 6, vol: 1, ha: r.u(-3, 3), hm: r.u(0, 40) }));
  s.at(600, 'set', 'playing', false).at(650, 'set', 'playing', true);
}

// Everything at random, at three sample rates.
for (const sr of [44100, 48000, 96000]) {
  const r = random(sr), s = scene('everything-' + sr, { sr, blocks: 6000, keep: 60, pads: 32 }).begin(), on = new Set();
  const spot = () => ({ ha: r.u(-Math.PI, Math.PI), hm: r.yes(.3) ? 0 : r.u(0, 80) });
  const sound = () => { const t0 = r.yes(.5) ? 0 : r.u(0, .9); return { sample: 1 + r.i(6), t0, t1: t0 ? Math.min(1, t0 + r.u(.01, .5)) : 1, reverse: r.yes(.3), loopXfade: r.yes(.5), detune: r.yes(.3) ? r.u(0, 100) : 0 }; };
  const add = (b, k) => { on.add(k); s.at(b, 'pad', k, pad(r.u(), r.u(), { ...spot(), ...sound(), vol: r.u(.2, 1) })); };
  for (let k = 0; k < 10; k++) add(0, k);
  s.at(0, 'params', { reach: 250, speed: 1.5 });
  for (let b = 5; b < 6000; b += 1 + r.i(25)) {
    const k = r.i(32), what = r.i(12);
    if (!on.has(k)) { if (on.size < 26 || what === 0) add(b, k); }
    else if (what === 0) { on.delete(k); s.at(b, 'pad', k, { active: false }); }
    else if (what === 1) s.at(b, 'pad', k, { ...sound() });
    else if (what === 2) s.at(b, 'pad', k, { reverse: r.yes(.5) });
    else if (what === 3) { const t0 = r.u(0, .9); s.at(b, 'pad', k, { t0, t1: t0 + r.u(.01, .1) }); }
    else if (what === 4) s.at(b, 'pad', k, spot());
    else if (what === 5) s.at(b, 'pad', k, { muted: r.yes(.3) });
    else if (what === 6) s.at(b, 'pad', k, { held: 1, tx: r.u(), ty: r.u() }).at(b + 1 + r.i(30), 'pad', k, { held: 2 });
    else if (what === 7) s.at(b, 'params', { grid: r.i(4), scale: r.i(16), centsStep: r.yes(.5) ? 10 : 50 });
    else if (what === 8) s.at(b, 'params', r.yes(.5) ? { reach: r.u(20, 600), speed: r.u(0, 4) } : { pitchMin: -r.i(37), pitchMax: r.i(37) });
    else if (what === 9) s.at(b, 'set', r.yes(.5) ? 'bounce' : 'freeze', r.yes(.3));
    else if (what === 10 && r.yes(.3)) s.at(b, 'set', 'playing', false).at(b + 5 + r.i(40), 'set', 'playing', true);
    else if (what === 11) s.at(b, 'set', 'aspect', r.u(1, 2.2));
  }
}

// ---------------------------------------------------------------- all of it
fs.rmSync(out, { recursive: true, force: true });
fs.mkdirSync(out);
for (const s of scenes) { const kept = s.run(); fs.writeFileSync(path.join(out, s.name + '.scene'), s.text()); save(s.name + '.ref', kept); }

// The built-in sounds: their length, and one stretch of 128 in every 32.
{
  const v = [];
  for (const s of sounds) { v.push(s.data.length); for (let i = 0; i + 128 <= s.data.length; i += 128 * 32) v.push(...s.data.subarray(i, i + 128)); }
  save('sounds.ref', v);
}
// The note of a circle that travels: rows of grid, scale, cents, lo, hi, st, held (NaN: no note yet), the note.
{
  const { travelPitch } = engineAt(48000), r = random(77), v = [];
  for (let walk = 0; walk < 120; walk++) {
    const grid = walk % 4, scale = r.i(16), cents = r.yes(.5) ? 10 : 50, lo = -r.i(37), hi = Math.max(lo + 1, r.i(37)), step = r.u(.05, 2);
    let st = r.u(lo, hi), held = NaN;
    for (let i = 0; i < 25; i++) {
      const line = travelPitch(grid, scale, st, lo, hi, cents, held);
      v.push(grid, scale, cents, lo, hi, st, held, line);
      held = line; st = r.yes(.04) ? r.u(lo, hi) : Math.max(lo, Math.min(hi, st + r.u(-step, step * 1.3)));
      if (r.yes(.1)) st = Math.round(st);                    // exactly on a line, or half way between two
    }
  }
  save('grid.ref', v, Float64Array);
}
console.log('total', (fs.readdirSync(out).reduce((a, f) => a + fs.statSync(path.join(out, f)).size, 0) / 1024).toFixed(0), 'KB');
