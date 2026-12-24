p='web/index.html';s=open(p).read()
def r(a,b,n=1):
    global s
    assert s.count(a)==n,(s.count(a),a); s=s.replace(a,b)
r("dying:false, next:null,","dying:false, next:null, hold:null,")
r("    const oldSample = pd.sample","""    if (pd.active && f.active !== false && (pd.hold || (pd.pg > DEAD && pd.env > 0 && this.cuts(pd, f)))) {
      const h = pd.hold || (pd.hold = {});                           // what would cut the sound waits until it has faded out
      for (const k in f) if (HELD.includes(k)) h[k] = f[k]; else pd[k] = f[k];
      if ((f.ha !== undefined || f.hm !== undefined) && f.sx === undefined) { pd.sx = 1; pd.sy = 1; }
      return;
    }
    if (f.active === false) pd.hold = null;
    const oldSample = pd.sample""")
r("  // A removed pad fades out before","""  // Another source or sample, the other way round, or a region that leaves the playhead out: the wave would jump.
  cuts (pd, f) {
    if (f.src !== undefined && f.src !== pd.src) return true;
    if (pd.src !== SRC_SAMPLE) return false;
    if ((f.sample !== undefined && f.sample !== pd.sample) || (f.reverse !== undefined && f.reverse !== pd.reverse)) return true;
    const s = this.samples.get(pd.sample);
    if (!s || (f.t0 === undefined && f.t1 === undefined)) return false;
    const n = s.data.length, a = (f.t0 === undefined ? pd.t0 : f.t0) * n, b = (f.t1 === undefined ? pd.t1 : f.t1) * n;
    return pd.pos < Math.floor(a) || pd.pos >= Math.floor(b) - 1;
  }
  swap (k, pd) {                             // faded out (or nothing to hear): now the change, and in again
    if (pd.env > 0 && pd.pg > DEAD && (pd.src !== SRC_SAMPLE || this.samples.has(pd.sample))) return;
    const f = pd.hold; pd.hold = null; pd.env = 0; this.setPad(k, f);
  }
  // A sample leaves the memory when no pad sounds with it any more.
  sweep () {
    for (let i = this.gone.length - 1; i >= 0; i--) {
      const id = this.gone[i];
      if (!this.pads.some(p => (p.active || p.dying) && p.sample === id)) { this.samples.delete(id); this.gone.splice(i, 1); }
    }
  }
  // A removed pad fades out before""")
r("const f = pd.next; pd.dying = false; pd.next = null;","const f = pd.next; pd.dying = false; pd.next = pd.hold = null;")
r("      if (pd.dying) this.buried(k, pd);\n","      if (pd.dying) this.buried(k, pd);\n      else if (pd.hold) this.swap(k, pd);\n")
r("        if (env < 1) env = Math.min(1, env + this.envStep);\n","        env = Math.max(0, Math.min(1, env + de));\n",2)
r("    let pg = pd.pg, env = pd.env, level = 0;\n","    let pg = pd.pg, env = pd.env, level = 0;\n    const de = pd.hold ? -this.cutStep : this.envStep;\n")
r("      let pos = pd.pos, pg = pd.pg, env = pd.env;\n","      let pos = pd.pos, pg = pd.pg, env = pd.env;\n      const de = pd.hold ? -this.cutStep : this.envStep;\n")
r("    this.smooth = 1 -","    this.cutStep = 1 / (CUT * sr);        // out, before a change that would cut it\n    this.gone = [];                       // samples taken out of the library, still sounding\n    this.smooth = 1 -")
r("const DEAD = 1e-3; ","const CUT = 0.01, HELD = ['src', 'sample', 'reverse', 't0', 't1'];\nconst DEAD = 1e-3; ")
r("case 'unsample': e.samples.delete(m.id); break;","case 'unsample': e.gone.push(m.id); break;")
r("    const p = this.p, lo = p.pitchMin, hi = Math.max(p.pitchMax, lo + 1);\n    for (let k","    if (this.gone.length) this.sweep();\n    const p = this.p, lo = p.pitchMin, hi = Math.max(p.pitchMax, lo + 1);\n    for (let k")
r("case 'sample': e.samples","case 'sample': e.gone = e.gone.filter(id => id !== m.id); e.samples")
r("New Pad (its circle grows little by little, so it comes in softly)","New Pad (its circle grows little by little, so it comes in softly)")
open(p,'w').write(s)
p='docs/DECISIONS.md';s=open(p).read()
a="  until then (C++: a second record per slot, no allocation).\n"
r(a,a+'''- Changes that would cut the wave of a sounding pad wait in `hold` while it fades out (10 ms), then it comes in again (3 ms): another source or sample,
  Reverse, a region that leaves the playhead out. Everything else in the message applies at once. A deleted sample leaves the engine's memory when no
  pad sounds with it any more.
''')
open(p,'w').write(s)
