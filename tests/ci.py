p='web/index.html';s=open(p).read()
def r(a,b,n=1):
    global s
    assert s.count(a)==n,(s.count(a),a); s=s.replace(a,b)
# engine
r("dying:false, next:null, hold:null,","dying:false, next:null, hold:null, held:0, tx:0, ty:0,")
r("const BIRTH = 0.8; ","const HELD_GLIDE = 0.015;                  // seconds: a circle held by hand follows it without steps\nconst BIRTH = 0.8; ")
r("    if (!this.freeze) for (const h of this.pads) {\n      if (!h.active) continue;\n","""    const follow = 1 - Math.exp(-dt / HELD_GLIDE);
    for (const h of this.pads) if (h.active && h.held) {               // by hand: 1 = held, 2 = let go, until it gets there
      h.x += (h.tx - h.x) * follow; h.y += (h.ty - h.y) * follow;
      if (h.held === 2 && Math.abs(h.tx - h.x) + Math.abs(h.ty - h.y) < 1e-3) h.held = 0;
    }
    if (!this.freeze) for (const h of this.pads) {
      if (!h.active || h.held) continue;
""")
# UI
r("'loopXfade', 'muted', 'src'].includes(k)","'loopXfade', 'muted', 'src', 'held', 'tx', 'ty'].includes(k)")
r("p = pads, all) {","",0)
r("? { active: true, hx: p.hx,","? { active: true, held: 0, hx: p.hx,")
r("let soundDragEnd = -1e9;","""// The centre of a circle can be taken by hand, also while it travels: it waits under the pointer and goes on from where it is left.
// Squares and handles are on top of it; with C down, the circles are.
let circleKey = false;
const circlePx = p => [p.x * view.w, p.y * view.h];
function hitCircle (x, y) {
  let best = null, d = 11;
  for (const p of pads) { const [cx, cy] = circlePx(p), q = Math.hypot(x - cx, y - cy); if (q <= d) { best = p; d = q; } }
  return best;
}
const EDGE = 0.9999;                   // 1 would come back on the other side
function holdCircle (p, x, y) {
  x = Math.max(0, Math.min(EDGE, x / view.w)); y = Math.max(0, Math.min(EDGE, y / view.h));
  if (!node) { p.x = x; p.y = y; }     // no engine yet: nothing else moves it
  post({ type: 'pad', i: p.slot, f: { held: 1, tx: x, ty: y } }); dirty = true;
}
function pointed (x, y) {              // what is under the pointer: { circle | handle | target }
  const c = circleKey && hitCircle(x, y); if (c) return { circle: c };
  const handle = hitHandle(x, y); if (handle) return { handle };
  const target = hit(x, y); if (target) return { target };
  return { circle: hitCircle(x, y) };
}
let soundDragEnd = -1e9;""")
r("const [x, y] = point(e), handle = hitHandle(x, y), target = handle ? null : hit(x, y);","const [x, y] = point(e), { handle, target, circle } = pointed(x, y);")
r("  const add = e.shiftKey || e.ctrlKey || e.metaKey;\n  if (target) {","""  const add = e.shiftKey || e.ctrlKey || e.metaKey;
  if (circle) {
    if (add) circle.selected = !circle.selected;
    else if (!circle.selected) pads.forEach(p => { p.selected = p === circle; });
    if (circle.selected) primaryId = circle.id;
    refreshPanel();
    const list = circle.locked ? [] : circle.selected ? selectedPads().filter(p => !p.locked) : [circle];     // as the squares: the selection together
    gesture = { id: e.pointerId, x, y, endX: x, endY: y, circle, moved: false, warned: false,
                held: list.map(p => { const [cx, cy] = circlePx(p); return { p, ox: cx - x, oy: cy - y }; }) };
    for (const { p, ox, oy } of gesture.held) holdCircle(p, x + ox, y + oy);
    canvas.style.cursor = circle.locked ? 'not-allowed' : 'grabbing';
    return;
  }
  if (target) {""")
r("  if (!gesture) { const h = hitHandle(x, y) || hit(x, y); canvas.style.cursor = h ? (h.locked && !hitHandle(x, y) ? 'pointer' : 'grab') : 'default'; return; }",
"""  if (!gesture) {
    const { handle, target, circle } = pointed(x, y), h = target || circle;
    canvas.style.cursor = handle ? 'grab' : h ? (h.locked ? 'pointer' : 'grab') : 'default'; return;
  }""")
r("  if (g.handle) { aimHandle(g.handle, x, y); return; }","""  if (g.handle) { aimHandle(g.handle, x, y); return; }
  if (g.circle) {
    if (g.circle.locked) { if (!g.warned) { toast('Pad ' + padNum(g.circle) + ' is locked'); g.warned = true; } return; }
    for (const { p, ox, oy } of g.held) if (pads.includes(p)) holdCircle(p, x + ox, y + oy);
    return;
  }""")
r("  if (!g.target && !g.handle && !g.sound && g.moved) {","  if (g.circle) for (const { p } of g.held) if (pads.includes(p)) post({ type: 'pad', i: p.slot, f: { held: 2 } });\n  if (!g.target && !g.handle && !g.circle && !g.sound && g.moved) {")
r("if (gesture && !gesture.target && !gesture.handle && !gesture.sound && gesture.moved) {","if (gesture && !gesture.target && !gesture.handle && !gesture.circle && !gesture.sound && gesture.moved) {")
i=s.index("  if (gesture && gesture.handle && gesture.moved) {");j=s.index("  if (gesture && gesture.sound && gesture.moved) {",i);b=s[i:j]
b=b.replace("  if (gesture && gesture.handle && gesture.moved) {\n    const p = gesture.handle, [hx, hy] = handlePx(p);","  if (gesture && (gesture.handle || gesture.circle && !gesture.circle.locked) && gesture.moved) {\n    const p = gesture.handle || gesture.circle, [hx, hy] = gesture.handle ? handlePx(p) : circlePx(p);")
b=b.replace("const t = p.hm > 0 ?","const t = gesture.circle ? padNote(p) + formatPitch(soundingSemitones(p)) + ' · ' + formatPan(padPan(p)) : p.hm > 0 ?")
assert b.count("gesture.circle")==4,b
s=s[:i]+b+s[j:]
r("    ctx.beginPath(); ctx.arc(cx, cy, hasSound(p) ? 7 : 4.5, 0, 2 * Math.PI);\n","""    if (gesture && gesture.circle && gesture.held.some(h => h.p === p)) { ctx.lineWidth = 3; ctx.beginPath(); ctx.arc(cx, cy, 11, 0, 2 * Math.PI); ctx.stroke(); ctx.lineWidth = 1; }     // held by hand
    ctx.beginPath(); ctx.arc(cx, cy, hasSound(p) ? 7 : 4.5, 0, 2 * Math.PI);
""")
r("  else if (k === 'f' || k === 'F') setFreeze","  else if (k === 'c' || k === 'C') circleKey = true;\n  else if (k === 'f' || k === 'F') setFreeze")
r("let toastTimer = null;","window.addEventListener('keyup', e => { if (e.key === 'c' || e.key === 'C') circleKey = false; });\nwindow.addEventListener('blur', () => { circleKey = false; });\nlet toastTimer = null;")
# help
r("""    <li>Drag a square around the field and hear""","""    <li>Take a circle by its centre (the small icon) and drag it, also while it travels: pitch, pan and volume follow your hand. It goes on from where you leave it.</li>
    <li>Drag a square around the field and hear""")
r("push it to the square's edge to stop it.</li>","""push it to the square's edge to stop it.</li>
    <li><b>By hand</b>: drag a circle by its centre. While you hold it, it waits for you; when you let it go, it goes on with its own direction and speed. The circles of
        the selected pads move together. If a square or a handle covers it (as when the pads have just started), hold <kbd>C</kbd> while you take it.</li>""")
r("<b>Lock</b>: the pad cannot be moved.","<b>Lock</b>: neither the square nor its circle can be moved by hand (the circle still travels).")
r("Repeat at once, it sounds only once: give the pads a push.","Repeat on “once”, it sounds only one time: pull the handles, or bring the circles together by hand.")
r("<kbd>F</kbd> freeze · <kbd>G</kbd>","<kbd>F</kbd> freeze · <kbd>C</kbd>+drag take a circle under a square · <kbd>G</kbd>")
r("(the original: 200, with the field 600 high).\n        A pad with no circle is silent.","(the original: 200, with the field 600 high).\n        A circle with no other one near is silent.")
r("The pad cannot be moved by accident.","The pad and its circle cannot be moved by hand.")
open(p,'w').write(s)
p='docs/DECISIONS.md';s=open(p).read()
r("- A circle cannot be dragged: only its handle steers it, and Reset Positions puts it back.\n","""- A circle can be taken by hand, also while it travels (owner, Dec 2026; before, only its handle steered it): by its centre, 11 px around the icon, as the
  circles are big and cover each other. It waits under the pointer (Freeze or not), and when it is let go it goes on with its direction and speed.
  The engine glides to the pointer in ~15 ms (`held`, `tx`, `ty`), so the pitch has no steps. The circles of the selected pads move together; Lock stops it.
  Squares and handles are on top; with C down the circles are, to take one out from under its square, where they start. Not Alt: Linux desktops use Alt+drag.
""")
open(p,'w').write(s)
