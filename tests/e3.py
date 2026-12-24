p='web/index.html';s=open(p).read()
def r(a,b):
    global s
    assert s.count(a)==1,a; s=s.replace(a,b)
i=s.index('        <button class="btn" id="scrambleBtn"');j=s.index('\n',i)+1;s=s[:i]+s[j:]
i=s.index('        <button class="btn" id="resetPosBtn"');j=s.index('\n',i)+1;reset=s[i:j]
s=s[:i]+s[j:]
tail='''title="Stop every pad (Esc)">Stop All</button>
      </div>
'''
r(tail,tail+reset[2:]+'''      <div class="sep"></div>
      <div class="row btns"><label style="width:50px">Scramble</label>
        <button class="btn" id="scrPads" style="flex:1;padding:0" title="Random places all over the field for the squares: how the plate answers. The circles stay. Acts on the selected pads, or on all of them; locked pads stay">Pads</button>
        <button class="btn" id="scrCircles" style="flex:1;padding:0" title="Random places all over the field for the circles: pitch, pan and volume. The squares stay. Acts on the selected pads, or on all of them; locked pads stay">Circles</button>
        <button class="btn" id="scrAll" style="flex:1;padding:0" title="Squares and circles, each to its own random place. Acts on the selected pads, or on all of them; locked pads stay">All</button></div>
''')
i=s.index("$('scrambleBtn').onclick");j=s.index("};\n",s.index("toast(sel.length ? 'Scrambled",i))+3
s=s[:i]+'''// Always the whole field: drawn inside the area of the selection, that area shrank every time.
function scramble (squares, circles) {
  const sel = targets(), list = (sel.length ? sel : pads).filter(p => !p.locked), at = () => 0.08 + Math.random() * 0.84;
  if (!list.length) { toast(pads.length ? 'All those pads are locked' : 'No pads'); return; }
  list.forEach(p => padField(p, { ...(squares ? { hx: at(), hy: at() } : {}), ...(circles ? { x: at(), y: at() } : {}) }));
  if (!ac) localProximity();
  toast((squares && circles ? 'Pads and circles' : squares ? 'Pads' : 'Circles') + ' scrambled · ' + (sel.length ? padsText(list) : 'every pad'));
}
$('scrPads').onclick = () => scramble(true, false);
$('scrCircles').onclick = () => scramble(false, true);
$('scrAll').onclick = () => scramble(true, true);
'''+s[j:]
r("Stop All (<kbd>Esc</kbd>), Scramble, Reset Positions. Up to 32 pads.</li>","Stop All (<kbd>Esc</kbd>), Reset Positions. Up to 32 pads.</li>\n    <li><b>Scramble</b> sends the selected pads (or all) to random places of the whole field: <b>Pads</b> moves the squares (the answer of the plate),\n        <b>Circles</b> the circles (pitch, pan and volume), <b>All</b> both, each on its own. Locked pads stay.</li>")
open(p,'w').write(s)
p='docs/DECISIONS.md';s=open(p).read()
r("- Scramble always draws","- Scramble is three buttons (owner, Dec 2026): Pads (squares), Circles, All (both, each to its own place). Words as Slicer's SCRAMBLE section, whose\n  buttons say only what they move; Lauki has one button, first called \"Randomise Loc\". Scrambling the squares no longer turns a bouncing circle.\n- Scramble always draws")
open(p,'w').write(s)
