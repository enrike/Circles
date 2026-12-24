p='web/index.html';s=open(p).read()
def r(a,b,n=1):
    global s
    assert s.count(a)==n,(s.count(a),a); s=s.replace(a,b)
# engine
r("SRC_PLUCK = 4;","SRC_PLUCK = 4, SRC_KLANG = 5;      // from Pluck on: struck, and then they ring by themselves")
r("PLUCK_LEVEL = 1.6;","PLUCK_LEVEL = 1.6, KLANG_LEVEL = 0.5;")
r("const LINES_LEVEL","// Klang (FishTank's): the partials of a struck object, from a bell (these) to a harmonic series (1, 2, 3...).\nconst KLANG = [1, 1.43, 2.14, 2.76, 3.69, 4.51, 5.83, 6.97, 8.16, 9.42, 11.07, 12.84], MAX_PARTIALS = KLANG.length;\nconst LINES_LEVEL")
r("    this.high = new Float32Array(MAX_PADS);","""    const Q2 = MAX_PADS * MAX_PARTIALS;                           // Klang: a bank of partials per pad
    this.kph = new Float64Array(Q2); this.kf = new Float32Array(Q2); this.ka = new Float32Array(Q2);     // phase, frequency, level now
    this.kin = new Float32Array(Q2); this.kn = new Int32Array(Q2); this.kd = new Float32Array(Q2);       // rise per sample and samples left of it, decay
    this.still = new Int32Array(MAX_PADS);
    this.high = new Float32Array(MAX_PADS);""")
r("{ s.on = false; s.pad = -1; } this.met[k] = 0; }","{ s.on = false; s.pad = -1; }\n    this.ka.fill(0, k * MAX_PARTIALS, (k + 1) * MAX_PARTIALS); this.kn.fill(0, k * MAX_PARTIALS, (k + 1) * MAX_PARTIALS); this.met[k] = 0;\n  }")
r("  free (k) { for","  free (k) {\n    for")
i=s.index("  trigger (k, pd, prox, m) {");j=s.index("  pluck (k, pd, st, amp) {")
t=s[i:j].replace("trigger (k, pd, prox, m)","trigger (k, rate, prox, m)").replace("pd.rate","rate")
a="      if (prox > this.high[k]) this.high[k] = prox;\n      else if (prox < this.high[k] - 0.002) {"
assert t.count(a)==1
t=t.replace(a,"      if (prox > this.high[k] + 1e-5) { this.high[k] = prox; this.still[k] = 0; }\n      else if (prox < this.high[k] - 0.002 || (this.still[k] += m) > this.sr * 0.15) {      // they part, or stay there")
t=t.replace("this.armed[k] = 1;\n","this.armed[k] = 1; this.still[k] = 0;\n",1).replace("{ this.armed[k] = 1; this.high[k] = prox; }","{ this.armed[k] = 1; this.high[k] = prox; this.still[k] = 0; }")
assert t.count("this.still[k] = 0")==3
s=s[:i]+t+"""  // Klang: a blow gives each partial its share; every one dies away on its own, the high ones first. Struck again while
  // it rings, it goes on from where it is (up to 1.5 times one blow): the phase never jumps.
  ratio (i, h) { return i === 0 ? 1 : KLANG[i] * (1 - h) + (i + 1) * h; }
  strike (k, pd, st, amp) {
    const o0 = k * MAX_PARTIALS, f0 = this.freq(pd, st), N = Math.max(2, Math.min(MAX_PARTIALS, Math.round(pd.partials)));
    const tilt = 1.6 - 0.8 * amp + 0.6 * pd.attack, ring = 0.3 + pd.decay * pd.decay * 9.7;      // softer blow, darker
    const rise = Math.max(1, Math.round(0.002 * Math.pow(750, pd.attack) * this.sr));
    let e = 0; for (let i = 0; i < N; i++) e += Math.pow(1 + i, -2 * tilt);
    const lev = amp * KLANG_LEVEL / Math.sqrt(e);
    for (let i = 0; i < N; i++) {
      const b = o0 + i, x = this.ratio(i, pd.harmonic), f = f0 * x; if (f > this.sr * 0.44) { this.kn[b] = 0; continue; }
      const A = lev * Math.pow(1 + i, -tilt), a = this.ka[b], d = this.kd[b] = 6.9078 * Math.pow(x, 0.8) / (ring * this.sr);
      if (a < 1e-5) { this.kph[b] = 0; this.kf[b] = f; }
      const goal = Math.min(Math.sqrt(a * a + A * A), 1.5 * A), left = Math.exp(-d * rise);
      this.kin[b] = Math.max(0, (goal - a * left) * d / (1 - left)); this.kn[b] = rise;
    }
  }
  klang (k, pd, st, m) {                    // -> the level of the pad's loudest partial, 1 = a full blow
    const o0 = k * MAX_PARTIALS, f0 = this.freq(pd, st), S = this.sinT, o = this.buf, follow = 1 - Math.exp(-m / (0.035 * this.sr));
    o.fill(0); let top = 0;
    for (let i = 0; i < MAX_PARTIALS; i++) {
      const b = o0 + i; let a = this.ka[b];
      if (a < 1e-5 && this.kn[b] <= 0) { this.ka[b] = 0; continue; }
      const f = f0 * this.ratio(i, pd.harmonic), over = f > this.sr * 0.44, g = Math.exp(-this.kd[b] * m), up = Math.min(m, this.kn[b]);
      this.kf[b] += (Math.min(f, this.sr * 0.44) - this.kf[b]) * follow;       // it follows its circle while it rings
      const to = over ? 0 : a * g + this.kin[b] * up, da = (to - a) / m, inc = this.kf[b] / this.sr;
      let ph = this.kph[b]; this.kn[b] -= up; if (over) this.kn[b] = 0;
      for (let j = 0; j < m; j++) {
        ph += inc; if (ph >= 1) ph -= 1;
        const x = ph * TABLE_N, q = x | 0;
        o[j] += (S[q] + (S[q + 1] - S[q]) * (x - q)) * a; a += da;
      }
      this.kph[b] = ph; this.ka[b] = to; if (to > top) top = to;
    }
    return Math.min(1, top / KLANG_LEVEL);
  }
"""+s[j:]
r("a plucked string takes it\n  // when it is plucked and then rings by itself.","a string or a Klang takes it\n  // when it is struck and then rings by itself.")
i=s.index("  synthPad (k, pd");j=s.index("  process (L, R, n) {",i);t=s[i:j]
t=t.replace("pluck = pd.src === SRC_PLUCK","struck = pd.src >= SRC_PLUCK").replace("target = !pluck","target = !struck").replace("if (pluck) y.free","if (struck) y.free").replace("pd.level = pluck ?","pd.level = struck ?")
a="""      if (pluck) {
        if (y.trigger(k, pd, prox, m)) { y.pluck(k, pd, st, prox); pd.starts++; }
        level = Math.max(level, y.strings(k, m));
      }"""
assert t.count(a)==1
t=t.replace(a,"""      if (struck) {
        const klang = pd.src === SRC_KLANG;
        if (y.trigger(k, klang ? pd.blows : pd.rate, prox, m)) { if (klang) y.strike(k, pd, st, prox); else y.pluck(k, pd, st, prox); pd.starts++; }
        level = Math.max(level, klang ? y.klang(k, pd, st, m) : y.strings(k, m));
      }""")
s=s[:i]+t+s[j:]
r("bright:.55, rate:2, level:0 }","bright:.55, rate:2, partials:8, harmonic:0, decay:.5, attack:0, blows:0, level:0 }")
# UI
r("  ['pluck',    'Pluck',    'A string, plucked while the circles meet.'],\n","  ['pluck',    'Pluck',    'A string, plucked while the circles meet.'],\n  ['klang',    'Klang',    'A bell or a piece of metal, struck when the circles meet.'],\n")
r("// Pluck: a vibration that dies away\n","// Pluck: a vibration that dies away\n  'M-5.5 3C-3.4 1.4 -4.2 -5 0 -5S3.4 1.4 5.5 3ZM-1.2 5.6H1.2',               // Klang: a bell\n")
r("rate: [0, 12, 2],\n","rate: [0, 12, 2],\n  partials: [2, 12, 8], harmonic: [0, 1, 0], decay: [0, 1, .5], attack: [0, 1, 0], blows: [0, 12, 0],\n")
r("[1, 2, 3, 4], 1,","[1, 2, 3, 4, 5], 1,")
r("once per meeting, when they are closest'],\n];","""once per meeting, when they are closest'],
  ['partials', 'Partials',  [5],    1,    v => String(v), 'How many partials the object has: few, a pure tone; many, bright metal'],
  ['harmonic', 'Harmonic',  [5],    0.01, pctText, 'The partials, from a bell (0 %) to a harmonic series, like a string (100 %)'],
  ['decay',   'Ring time',  [5],    0.01, v => (0.3 + v * v * 9.7).toFixed(1) + ' s', 'How long it rings; the high partials die first'],
  ['attack',  'Attack',     [5],    0.01, v => { const t = 0.002 * Math.pow(750, v); return t < 0.1 ? Math.round(t * 1000) + ' ms' : t.toFixed(1) + ' s'; }, 'From a hard blow to a sound that swells'],
  ['blows',   'Repeat',     [5],    0.1,  v => v > 0 ? v.toFixed(1) + ' /s' : 'once', 'Blows per second while the circles meet. All the way left: once per meeting, when they are closest'],
];""")
r("const hasSound = p =>","const isStruck = p => p.src >= 4;           // Pluck and Klang: they sound by blows\nconst hasSound = p =>")
r("p.src !== 4","!isStruck(p)")
r("p.src === 4 ?","isStruck(p) ?",4)
r("if (p.src === 4) continue;","if (isStruck(p)) continue;")
r("// Pluck has no entry here: its square rings at every pluck (p.ring).","// Pluck and Klang have no entry here: they ring at every blow (p.ring), a square and two circles.")
r("      ctx.strokeRect(x - s / 2, y - s / 2, s, s); ctx.globalAlpha = 1; ctx.lineWidth = 1;\n","""      if (p.src === 5) for (const q of [k, k - 0.3]) { if (q > 0) { ctx.beginPath(); ctx.arc(x, y, b * (0.7 + 1.1 * hit * q), 0, 2 * Math.PI); ctx.stroke(); } }
      else ctx.strokeRect(x - s / 2, y - s / 2, s, s);
      ctx.globalAlpha = 1; ctx.lineWidth = 1;
""")
# help
r("one of SonicPen's four synthesis sources.","one of five synthesis sources (four from SonicPen, Klang from FishTank).")
r("<b>Note</b> (the four synthesis sources)","<b>Note</b> (the synthesis sources)")
r("a ring at every pluck (Pluck),","a ring at every pluck (Pluck), two round ones at every blow (Klang),")
r("which rings on when the circles part.</li>\n","""which rings on when the circles part.</li>
    <li><b>Klang</b>: a bell or a piece of metal, struck once every time its circle meets another one (Repeat: that many times per second), harder and brighter
        the closer they are. Partials: how rich it is; Harmonic: from a bell to a string; Ring time; Attack: from a hard blow to a slow swell. It follows
        the height of its circle while it rings. With still circles and Repeat at once, it sounds only once: give the pads a push.</li>
""")
open(p,'w').write(s)
