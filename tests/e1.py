p='web/index.html';s=open(p).read()
def r(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
r('title="The sound of the selected pad(s). Several selected: every one takes it."','title="The sound of the selected pad(s), or of every pad when none is selected"')
r('''        </div>
        <div class="sep"></div>
        <div class="row"><label class="wide" title="Play the region backwards. Also in the right-click menu">Reverse''','''        </div>
      </div>
      <div class="sep sampleOnly"></div>
      <div class="row sampleOnly"><label class="wide" title="Play the region backwards. Also in the right-click menu">Reverse''')
r('''id="revSeg" style="--on:#7c3aed"></div></div>
      </div>
''','''id="revSeg" style="--on:#7c3aed"></div></div>
''')
r('''  // sample menu: the primary pad's sample, else the last chosen
''','''  // sample menu: the primary pad's sample; none selected: the one every pad has, or none, so that any choice applies
  const all = p ? [] : sourcePads(), common = all.length && all.every(q => !q.src && q.sampleId === all[0].sampleId) ? all[0].sampleId : 0;
  const shown = synth ? 0 : p ? p.sampleId : all.length ? common : lastSampleId;
''')
r("if (!library.length || (p && (!p.sampleId || synth))) m.add","if (!getSample(shown)) m.add")
r("  m.value = String(synth ? 0 : p && p.sampleId ? p.sampleId : p ? 0 : lastSampleId || (library[0] ? library[0].id : 0));\n","  m.value = String(shown);\n")
r("$('delBtn').disabled = !library.length || synth;","$('delBtn').disabled = !+m.value;")
r('''  for (const [id, key] of [['revSeg', 'reverse'], ['muteSeg', 'muted'], ['lockSeg', 'locked']])
    $(id).querySelectorAll('button').forEach((b, i) => b.classList.toggle('on', !!(p && p[key]) === (i === 1)));''','''  for (const [id, key, q] of [['revSeg', 'reverse', p || all[0]], ['muteSeg', 'muted', p], ['lockSeg', 'locked', p]])
    $(id).querySelectorAll('button').forEach((b, i) => b.classList.toggle('on', !!(q && q[key]) === (i === 1)));''')
r("function padToggle (key) {","function padToggle (key, list = targets) {")
r("for (const p of targets()) { if (field","for (const p of list()) { if (field")
r("['rev', 'mute', 'lock'].forEach(padToggle);","padToggle('mute'); padToggle('lock'); padToggle('rev', () => sourcePads());")
r('''  lastSampleId = id; lastSound.src = 0;
  const t = targets();
  t.forEach(p => setPadSample(p, id));
  if (!t.length) toast(getSample(id).name + ': click a pad to give it this sound');
''','''  lastSampleId = id; lastSound.src = 0; armedSampleId = 0;
  sourcePads().forEach(p => setPadSample(p, id));
  if (!targets().length) toast(getSample(id).name + (pads.length ? ' on every pad.' : ' goes to the next new pad.'));
''')
r("// Region and Reverse need a selected pad","// Region needs a selected pad: each one has its own waveform")
r("the source and the synthesis controls change all of them.","it changes all of them (only Region needs a selected pad).")
open(p,'w').write(s)
p='docs/DECISIONS.md';s=open(p).read()
r("selected (as Scramble); the badge says which.","selected (as Scramble); the badge says which. The Sample menu and Reverse do the same (owner, Dec 2026); only Region needs a\n  selected pad, as each pad has its own waveform. None selected and different samples: the menu shows none, so that any choice applies.")
open(p,'w').write(s)
p='docs/STATUS.md';s=open(p).read()
i=s.index("- With no pad selected, SOUND SOURCE says");j=s.index("\n## Not started");s=s[:i]+s[j:]
open(p,'w').write(s)
