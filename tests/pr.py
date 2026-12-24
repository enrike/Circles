def ed(p,l):
    s=open(p).read()
    for a,b in l: assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
    open(p,'w').write(s)
W='web/index.html'; h=open(W).read()
i=h.index('<script id="pitchgrid">') if '<script id="pitchgrid">' in h else None
import re
m=re.search(r'<script[^>]*id="pitchgrid"[^>]*>',h); 
h=h[:m.start()]+'<!-- The presets: the four files of presets/, the same (guide, "Presets") -->\n<script type="application/json" id="presets">\n[]\n</script>\n'+h[m.start():]
open(W,'w').write(h)
ed(W,[
("  setImage(d.image || null);\n  if (typeof d.vol","  const keeps = !('samples' in d);                          // a preset carries no samples nor image: the user's stay\n  if (!keeps || d.image) setImage(d.image || null);\n  if (typeof d.vol"),
("    pads = []; nextPadId = 1;\n    for (const q of d.pads.slice(0, MAX_PADS)) {\n      const item = q.sample ? library.find(x => x.name === q.sample) : null;",
"""    const before = pads; pads = []; nextPadId = 1;
    for (const q of d.pads.slice(0, MAX_PADS)) {
      const own = keeps && !('sample' in q) ? before[pads.length] || {} : null;       // each pad keeps its sample and region; a new one takes the last sample
      const item = own ? getSample(own.sampleId) || getSample(lastSampleId) || library[0] : q.sample ? library.find(x => x.name === q.sample) : null;"""),
("t0: Array.isArray(q.trim) ? q.trim[0] : 0, t1: Array.isArray(q.trim) ? q.trim[1] : 1,\n                  sampleId: item ? item.id : 0, pending: item ? null : q.sample || null });",
 "t0: Array.isArray(q.trim) ? q.trim[0] : own ? own.t0 ?? 0 : 0, t1: Array.isArray(q.trim) ? q.trim[1] : own ? own.t1 ?? 1 : 1,\n                  sampleId: item ? item.id : 0, pending: item ? null : own ? own.pending || null : q.sample || null });"),
("function applySession (d, quiet) {","function applySession (d, quiet, preset) {"),
("  if (!quiet) toast('Session loaded · '","  if (preset) toast('Preset \"' + preset + '\" loaded · ' + pads.length + ' pads' + (pads.some(p => !p.src && !p.sampleId) ? '. Load a sample to hear it all' : ''));\n  else if (!quiet) toast('Session loaded · '"),
("function refreshSessionMenu () {","""// Presets (guide, "Presets"): four sessions inside the page. The state keeps only the names of the ones taken off the list, never the presets.
const PRESETS = JSON.parse($('presets').textContent).map(({ name, data }) => ({ name, data, preset: true }));
let removedPresets = [];
const niceName = n => n.replace(/\\.json$/i, '');
function withPresets (list) { return [...PRESETS.filter(p => !removedPresets.includes(p.name) && !list.some(s => s.name === p.name)), ...list]; }     // a file of the user with the same name wins
function pickSession (i) { st.session = i; const s = st.sessions[i]; if (s) applySession(s.data, false, s.preset && niceName(s.name)); refreshSessionMenu(); dirty = true; }
function refreshSessionMenu () {"""),
("m.add(new Option(s.name, i))","m.add(new Option(niceName(s.name), i))"),
("$('sessionMenu').onchange = e => { st.session = +e.target.value; if (st.session >= 0) applySession(st.sessions[st.session].data); refresh(); dirty = true; };\n",
"""$('sessionMenu').onchange = e => pickSession(+e.target.value);
// A menu tells nothing when the entry it already shows is picked: while it is open it shows none, so that picking it again reloads it.
$('sessionMenu').addEventListener('pointerdown', () => { if (st.session >= 0) { $('sessionMenu').selectedIndex = -1; menuOpened = performance.now(); } });
let menuOpened = 0;
const menuClosed = () => { const m = $('sessionMenu'); if (m.selectedIndex < 0 && performance.now() - menuOpened > 250) m.value = st.session; };
window.addEventListener('pointermove', menuClosed); $('sessionMenu').addEventListener('blur', menuClosed); $('sessionMenu').addEventListener('keyup', menuClosed);
"""),
("$('sessDel').onclick = () => { if (st.session < 0) return; st.sessions.splice(st.session, 1); st.session = -1; refreshSessionMenu(); dirty = true; };",
"""$('sessDel').onclick = () => {
  const s = st.sessions[st.session]; if (!s) return;
  if (PRESETS.some(p => p.name === s.name)) removedPresets.push(s.name);
  st.sessions.splice(st.session, 1); st.session = -1; refreshSessionMenu(); dirty = true;
  if (s.preset) toast('Removed the preset "' + niceName(s.name) + '" from the list');
};"""),
("if (d.app && d.app !== 'Circles') throw 0; st.sessions.push(","if (d.app && d.app !== 'Circles') throw 0; st.sessions = st.sessions.filter(s => !(s.preset && s.name === f.name)); st.sessions.push("),
("      sessions: st.sessions.map(","      sessions: st.sessions.filter(s => !s.preset).map("),
("session: st.session, sampler: {","session: st.sessions[st.session] ? st.sessions[st.session].name : null, removedPresets, sampler: {"),
("    st.sessions = Array.isArray(saved.sessions) ? saved.sessions : []; st.session = saved.session ?? -1;\n",
"""    const mine = Array.isArray(saved.sessions) ? saved.sessions : [], sel = typeof saved.session === 'number' ? (mine[saved.session] || {}).name : saved.session;      // a number: before the presets
    if (Array.isArray(saved.removedPresets)) removedPresets = saved.removedPresets.filter(n => typeof n === 'string');
    st.sessions = withPresets(mine); st.session = st.sessions.findLastIndex(s => s.name === sel);
"""),
("try {\n  const saved = JSON.parse(localStorage.getItem('circles.pads.state')","st.sessions = withPresets([]);\ntry {\n  const saved = JSON.parse(localStorage.getItem('circles.pads.state')"),
("    <li>Meters in dBFS with peak hold","""    <li><b>Presets</b>: the Session menu comes with four, <b>1 Calm</b>, <b>2 Rhythm</b>, <b>3 Melody</b> and <b>4 Extreme</b>, to start from. They bring their pads and settings, and leave your
        samples and your background image as they are. Pick one again to go back to it; Save writes your version to a new file. <b>×</b> takes one off the list for good.</li>
    <li>Meters in dBFS with peak hold"""),
])
