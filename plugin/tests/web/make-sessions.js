// Clinamen — real sessions of the web, for the C++ tests to open. Usage (it needs Playwright with its Chromium, and the history of the repository):
//   node plugin/tests/web/make-sessions.js               writes reference/sessions.json: sessions saved by the web, by its versions of before too, and what
//                                                        web/index.html (frozen at 213b879) makes of each one when it opens it and saves it again
//   node plugin/tests/web/make-sessions.js <folder>      opens in the web the sessions that `clinamen_plugin_tests <folder>` has saved there, and compares
// SPDX-License-Identifier: GPL-3.0-or-later
'use strict';
const fs = require('fs'), path = require('path'), { execFileSync } = require('child_process'), { chromium } = require('playwright');
const root = path.join(__dirname, '../../..'), frozen = fs.readFileSync(path.join(root, 'web/index.html'), 'utf8');
// the versions whose sessions say something else than the ones before
const OLD = { granular: 'd2b8e8f', 'pads, no sources nor handles': '92bf937', 'sources, no plate': '6a00cde', 'plate, one crossfade for all': 'a8ba20f',
              'a crossfade per pad': 'a8a60a4', 'the last that says Circles': '8f9efa1', 'the first that says Clinamen': 'fc64c7a' };

// Everything changed at random, always the same; it runs in the page, whose names are those of its version.
const scramble = seed => {
  const next = () => { seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0; return (seed >>> 8) / 16777216; };
  const u = (a = 0, b = 1) => a + (b - a) * next(), yes = p => next() < p, one = l => l[Math.floor(next() * l.length)];
  const s = st.settings;
  s.speed = u(0, 3); s.reach = u(40, 600); s.pitchMin = -Math.floor(u(0, 37)); s.pitchMax = Math.floor(u(1, 37));
  st.vol = u(0, 1); st.bounce = yes(.5); st.freeze = yes(.5);
  if (typeof pads === 'undefined') return JSON.stringify(sessionData());        // the granular one
  s.grid = Math.floor(u(0, 4)); s.scale = Math.floor(u(0, SCALES.length)); s.background = one(['#ffffff', '#102030', '#fedcba']);
  if ('loopXfade' in s) s.loopXfade = true;
  for (const k of ['plate', 'plateRing', 'plateDamp']) if (k in s) s[k] = u();
  if ('plateSize' in s) s.plateSize = u(.25, .75);
  while (pads.length < 14) createPad({ sampleId: one(library).id });
  for (const p of pads) {
    Object.assign(p, { hx: u(), hy: u(), x: u(0, .999), y: u(0, .999), sx: one([-1, 1]), sy: one([-1, 1]), volDb: u(-60, 6), reverse: yes(.5), muted: yes(.3), locked: yes(.3), t0: u(0, .5), t1: u(.51, 1), sampleId: yes(.2) ? 0 : one(library).id });
    if (p.sampleId === 0 && yes(.7)) p.pending = 'gone ' + one([1, 2]) + '.wav';
    if ('loopXfade' in p) p.loopXfade = yes(.5);
    if ('ha' in p) { p.ha = u(-3.1, 6.2); p.hm = yes(.2) ? 0 : u(0, 80); }
    if (typeof SYNTH !== 'undefined') { p.src = Math.floor(u(0, SOUND_SRC.length)); for (const k in SYNTH) { const [lo, hi] = SYNTH[k]; p[k] = ['note', 'bands', 'sync', 'partials', 'harmonic'].includes(k) ? Math.round(u(lo, hi)) : u(lo, hi); } }
  }
  return JSON.stringify(sessionData());
};

(async () => {
  const browser = await chromium.launch();
  const open = async html => {
    const page = await (await browser.newContext({ viewport: { width: 1280, height: 990 } })).newPage(), file = path.join(require('os').tmpdir(), 'clinamen-' + process.pid + '.html');
    fs.writeFileSync(file, html); await page.goto('file://' + file); fs.unlinkSync(file); await page.waitForTimeout(150);
    return page;
  };
  const web = await open(frozen);
  // `before`: what was open. The shape of the field gives the handles of the sessions that have none
  const through = (session, before) => web.evaluate(([d, b]) => { view.aspect = 1.25; if (b) applySession(JSON.parse(b), true); applySession(JSON.parse(d), true); return JSON.stringify(sessionData()); }, [session, before]);

  if (process.argv[2]) {
    let bad = 0;
    const same = (a, b, at) => {
      if (typeof a === 'number' && typeof b === 'number') { if (Math.abs(a - b) > 1e-4) { bad++; console.log('  ' + at, a, b); } }
      else if (a && b && typeof a === 'object' && typeof b === 'object') for (const k of new Set([...Object.keys(a), ...Object.keys(b)])) same(a[k], b[k], at + '.' + k);
      else if (a !== b) { bad++; console.log('  ' + at, a, b); }
    };
    const files = fs.readdirSync(process.argv[2]).filter(f => /\.json$/.test(f));
    for (const f of files) {
      const text = fs.readFileSync(path.join(process.argv[2], f), 'utf8'), a = JSON.parse(text), b = JSON.parse(await through(text));
      for (const d of [a, b]) { delete d.version; delete d.samples; delete d.activeSample; if (d.image) delete d.image.id; }        // the web has its own library, and no paths
      const was = bad; same(a, b, ''); console.log((bad === was ? '[ok]   ' : '[FAIL] ') + f + ': ' + a.pads.length + ' pads');
    }
    await browser.close();
    console.log(!files.length ? 'NOTHING TO OPEN' : bad ? bad + ' DIFFERENCES' : 'ALL OK'); process.exit(bad || !files.length ? 1 : 0);
  }

  const cases = [], add = async (name, session, before) => {
    const result = JSON.parse(await through(session, before));
    if (result.image) delete result.image.id;               // a new one every time
    cases.push({ name, ...(before ? { before: JSON.parse(before) } : {}), session: JSON.parse(session), result });
  };
  let seed = 1;
  for (const [name, commit] of Object.entries(OLD)) {
    const page = await open(execFileSync('git', ['show', commit + ':web/index.html'], { cwd: root, encoding: 'utf8', maxBuffer: 1e8 }));
    await add(name, await page.evaluate(`(${scramble})(${seed++})`));
    await page.close();
  }
  const now = await open(frozen);
  for (let i = 0; i < 3; i++) await add('the frozen web, ' + (i + 1), await now.evaluate(`(${scramble})(${seed++})`));
  const image = JSON.stringify({ ...JSON.parse(await now.evaluate(`(${scramble})(${seed++})`)), image: { name: 'score.png', id: 'x', amount: .5, fit: 'crop', data: await now.evaluate(() => { const c = document.createElement('canvas'); c.width = c.height = 2; return c.toDataURL('image/png'); }) } });
  await add('with an image', image);
  // the sounds and the image that were there stay. None is missing: the web gives the last sample to that pad, and the apps keep it waiting (docs/DECISIONS.md)
  const before = image.replace(/"gone \d\.wav"/g, '"glass.wav"');
  for (const f of fs.readdirSync(path.join(root, 'presets')).sort()) await add('preset ' + f, fs.readFileSync(path.join(root, 'presets', f), 'utf8'), before);
  await browser.close();
  fs.writeFileSync(path.join(__dirname, 'reference/sessions.json'), JSON.stringify(cases, null, 0).replace(/\},\{"name"/g, '},\n{"name"') + '\n');
  for (const c of cases) console.log(c.name + ': ' + (c.session.pads ? c.session.pads.length + ' pads' : 'no pads') + ' -> ' + c.result.pads.length);
})();
