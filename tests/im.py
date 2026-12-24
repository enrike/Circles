from ed import *
run([ed('web/index.html',[
# UI
("""Hide Guides (G)</button>
      </div>
""","""Hide Guides (G)</button>
      </div>
      <div class="row"><label style="width:52px" title="A picture of yours behind the field. It changes nothing in the sound">Image</label>
        <button class="btn small" id="imgBtn" style="flex:1;min-width:0;height:22px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap"></button>
        <button class="btn danger small" id="imgDel" style="width:22px;height:22px;padding:0" title="Remove the background image">×</button></div>
      <div class="row imgOnly"><label style="width:52px">Amount</label>
        <input type="range" id="imgAmount" min="0" max="1" step="0.01" title="How much of the image shows over the background colour (double-click: 35%)"><span class="val" id="imgAmountVal"></span></div>
      <div class="row imgOnly"><label class="wide" title="Stretch: every pad stays on the same point of the image when the window changes. Crop: the image keeps its proportions and fills the field">Fit</label><div class="seg" id="imgFit"></div></div>
"""),
("<input type=\"file\" id=\"fileSession\"","<input type=\"file\" id=\"fileImage\" accept=\"image/png,image/jpeg,image/webp,.png,.jpg,.jpeg,.webp\" hidden>\n<input type=\"file\" id=\"fileSession\""),
("Drop audio files (or Circles sessions) to load them","Drop audio files, Circles sessions or a background image"),
("  settings: { ...DEFAULTS }, vol: 0.8,","  settings: { ...DEFAULTS }, image: null, vol: 0.8,"),
# drawing
("function gridLayer () {","""// Background image (UI only): drawn once, over the background colour, into a layer that is made again only when something of it changes.
let backCache = null, backKey = '';
function backLayer () {
  const im = st.image, dpr = window.devicePixelRatio || 1, W = Math.round(view.w * dpr), H = Math.round(view.h * dpr);
  const key = [W, H, im.id, im.amount, im.fit, st.settings.background].join();
  if (key === backKey) return backCache;
  backKey = key; backCache = backCache || document.createElement('canvas'); backCache.width = W; backCache.height = H;
  const g = backCache.getContext('2d'), iw = im.el.naturalWidth, ih = im.el.naturalHeight;
  g.fillStyle = st.settings.background; g.fillRect(0, 0, W, H);
  g.globalAlpha = im.amount; g.imageSmoothingQuality = 'high';
  if (im.fit === 'crop') { const k = Math.max(W / iw, H / ih); g.drawImage(im.el, (W - iw * k) / 2, (H - ih * k) / 2, iw * k, ih * k); }
  else g.drawImage(im.el, 0, 0, W, H);
  return backCache;
}
function gridLayer () {"""),
("  ctx.fillStyle = st.settings.background; ctx.fillRect(0, 0, W, H);\n  sand.draw(W, H);","  if (st.image && st.image.el) ctx.drawImage(backLayer(), 0, 0, W, H);\n  else { ctx.fillStyle = st.settings.background; ctx.fillRect(0, 0, W, H); }\n  sand.draw(W, H);"),
# logic
("// ---------------------------------------------------------------- sessions\nfunction sessionData () {","""// ---------------------------------------------------------------- background image
// st.image: { name, id, data (a small copy, as a data URL, that goes into the sessions), amount, fit, el (the decoded image) }
const IMAGE_SIDE = 1600, IMAGE_CHARS = 600000, IMAGE_AMOUNT = 0.35, IMAGE_STORE = 'circles.pads.images';
const imageId = d => { let h = 2166136261; for (let i = 0; i < d.length; i++) h = Math.imul(h ^ d.charCodeAt(i), 16777619); return (h >>> 0).toString(36) + '-' + d.length; };
const isImage = f => /\\.(png|jpe?g|webp)$/i.test(f.name) || /^image\\/(png|jpeg|webp)$/.test(f.type);
const imageOk = d => typeof d === 'string' && d.length < 8e6 && /^data:image\\/(png|jpeg|webp);base64,[a-z0-9+/=]+$/i.test(d);
function setImage (o) {                      // o: null or { name, data, amount, fit }
  st.image = null; needDraw = true;
  if (o && imageOk(o.data)) {
    const im = st.image = { name: String(o.name || 'image'), id: imageId(o.data), data: o.data, amount: Number.isFinite(o.amount) ? Math.max(0, Math.min(1, o.amount)) : IMAGE_AMOUNT,
                            fit: o.fit === 'crop' ? 'crop' : 'stretch', el: null }, el = new Image();
    el.onload = () => { if (st.image === im) { im.el = el; needDraw = true; } };
    el.onerror = () => { if (st.image === im) { st.image = null; refresh(); toast('Could not read the image ' + im.name); dirty = true; } };
    el.src = o.data;
  }
  refresh(); dirty = true;
}
async function loadImage (file) {            // a copy of up to 1600 px, light enough for a session: JPEG, or PNG when it has holes
  let bmp;
  try { bmp = await createImageBitmap(file); } catch { toast('Could not read the image ' + file.name); return; }
  const c = document.createElement('canvas'), g = c.getContext('2d', { willReadFrequently: true });
  let k = Math.min(1, IMAGE_SIDE / Math.max(bmp.width, bmp.height)), data = '';
  for (let turn = 0; turn < 8; turn++, k *= 0.75) {
    c.width = Math.max(1, Math.round(bmp.width * k)); c.height = Math.max(1, Math.round(bmp.height * k));
    g.imageSmoothingQuality = 'high'; g.drawImage(bmp, 0, 0, c.width, c.height);
    let holes = false;
    if (!/jpe?g$/i.test(file.type || file.name)) { const px = g.getImageData(0, 0, c.width, c.height).data; for (let i = 3; i < px.length && !holes; i += 4) holes = px[i] < 250; }
    data = holes ? c.toDataURL('image/png') : c.toDataURL('image/jpeg', 0.82);
    if (data.length <= IMAGE_CHARS) break;
  }
  bmp.close();
  setImage({ name: file.name, data, amount: st.image ? st.image.amount : IMAGE_AMOUNT, fit: st.image ? st.image.fit : 'stretch' });
  toast('Background image: ' + file.name);
}
$('imgBtn').onclick = () => $('fileImage').click();
$('fileImage').onchange = e => { if (e.target.files[0]) loadImage(e.target.files[0]); e.target.value = ''; };
$('imgDel').onclick = () => { setImage(null); toast('Background image removed'); };
$('imgAmount').oninput = e => { if (st.image) { st.image.amount = +e.target.value; refresh(); dirty = true; } };
$('imgAmount').ondblclick = () => { if (st.image) { st.image.amount = IMAGE_AMOUNT; refresh(); dirty = true; } };
seg($('imgFit'), [['Stretch', 'stretch'], ['Crop', 'crop']], () => st.image ? st.image.fit : '', v => { if (st.image) { st.image.fit = v; dirty = true; } });
controls.push(() => {
  const im = st.image; document.querySelectorAll('.imgOnly').forEach(e => { e.style.display = im ? '' : 'none'; });
  $('imgBtn').textContent = im ? im.name : 'Load Image'; $('imgBtn').title = im ? im.name + '. Click to choose another' : 'Load a PNG, JPG or WebP (also: drop it on the window)';
  $('imgDel').style.display = im ? '' : 'none';
  if (im) { $('imgAmount').value = im.amount; $('imgAmountVal').textContent = Math.round(im.amount * 100) + '%'; }
});
// The browser keeps about 5 MB per page. The state is written every second, so it only names its images (by id), and their data goes apart, written when it changes.
let imagesKept = '';
const lightImage = d => d && d.image && d.image.data ? { ...d, image: { ...d.image, id: d.image.id || imageId(d.image.data), data: undefined } } : d;
function keepImages () {
  const all = {}, now = st.image, add = i => { if (i && i.data) all[i.id || (i.id = imageId(i.data))] = i.data; };
  add(now); [...st.sessions].reverse().forEach(s => add(s.data.image));
  const key = Object.keys(all).join(); if (key === imagesKept) return;
  let room = 3e6; const out = {}; let left = 0;
  for (const id in all) if (all[id].length <= room) { room -= all[id].length; out[id] = all[id]; } else left++;
  try { localStorage.setItem(IMAGE_STORE, JSON.stringify(out)); } catch { left = Object.keys(all).length; }
  imagesKept = key;
  if (left) toast('No room in the browser for ' + left + (left > 1 ? ' background images' : ' background image') + ': save the session to keep it');
}
function storedImages () { try { return JSON.parse(localStorage.getItem(IMAGE_STORE) || '{}') || {}; } catch { return {}; } }

// ---------------------------------------------------------------- sessions
function sessionData () {"""),
("backgroundColor: background, vol:","backgroundColor: background, ...(st.image ? { image: { name: st.image.name, id: st.image.id, amount: st.image.amount, fit: st.image.fit, data: st.image.data } } : {}), vol:"),
("  if (typeof d.vol === 'number') st.vol = d.vol;\n","  setImage(d.image || null);\n  if (typeof d.vol === 'number') st.vol = d.vol;\n"),
("  loadFiles(files.filter(f => !isSession(f)), onto);","  const image = files.find(isImage); if (image) loadImage(image);\n  loadFiles(files.filter(f => !isSession(f) && !isImage(f)), onto);"),
("items.every(i => i.type === 'application/json')","items.every(i => i.type === 'application/json' || i.type.startsWith('image/'))"),
("JSON.stringify({ ...sessionData(), guides","JSON.stringify({ ...lightImage(sessionData()), guides"),
("      sessions: st.sessions, session: st.session, sampler: {","      sessions: st.sessions.map(s => s.data.image ? { ...s, data: lightImage(s.data) } : s), session: st.session, sampler: {"),
("  } catch {}\n  dirty = false;\n","  } catch {}\n  keepImages(); dirty = false;\n"),
("  if (saved && saved.app === 'Circles' && Array.isArray(saved.pads)) {\n","  if (saved && saved.app === 'Circles' && Array.isArray(saved.pads)) {\n    const kept = storedImages(); for (const d of [saved, ...(saved.sessions || []).map(s => s.data)]) if (d && d.image) d.image.data = kept[d.image.id];\n"),
("confirmButton($('sessNew'), () => {             // Lauki: empty pads and default settings; the library stays\n","confirmButton($('sessNew'), () => {             // Lauki: empty pads and default settings; the library stays\n  setImage(null);\n"),
("confirmButton($('sessReset'), () => {           // parameters, settings and pad layout back; sounds and samples stay\n","confirmButton($('sessReset'), () => {           // parameters, settings and pad layout back; sounds and samples stay\n  setImage(null);\n"),
("rounded to as it moves; Off = it glides. <b>Background</b>, <b>Guides</b>","rounded to as it moves; Off = it glides. <b>Background</b> (its colour), <b>Guides</b>"),
("    <li>Meters in dBFS with peak hold","""    <li><b>Image</b>: a picture of yours (PNG, JPG or WebP) behind the field, from the button or dropped on the window. <b>Amount</b> mixes it with the background
        colour. <b>Stretch</b> fits it to the field, so every pad stays on the same point of the image whatever the window; <b>Crop</b> keeps its proportions.
        <b>×</b> removes it. It changes nothing in the sound. The sessions carry a small copy of it.</li>
    <li>Meters in dBFS with peak hold"""),
]),
ed('docs/DECISIONS.md',[("@@END@@","""## Background image (trial, Dec 2026)
Owner's idea for every app, tried first here; the guide comes after the owner's judgement. UI only, nothing in the sound.
- SETTINGS, Image: Load Image / its name, × to remove; Amount (35 % at first, so that pads and guides read well) over the background colour; Fit: Stretch
  (default) or Crop. Also dropped on the window, on a pad too: it is always the background. Audio and .json as before.
- Stretch by default because the places of the pads are relative to the field: each one stays on the same point of the image when the window changes.
- Under the sand, the guides and the circles; also in full screen; G does not hide it. One cached layer, never scaled per frame.
- Sessions carry a copy (`image`: name, id, amount, fit, data), up to 1600 px and 600 000 characters, JPEG or PNG when it is transparent: the file opens whole
  anywhere. In JUCE a path is possible, but a copy travels better. In the browser the images are kept apart from the state (about 5 MB for all).
- `reset to default` and `new session` remove it, as they do with the background colour.
""")]),
ed('docs/STATUS.md',[("- Per pad: Detune (random pitch)","- Background image behind the field (SETTINGS, Image): a trial, waiting for the owner's judgement.\n- Per pad: Detune (random pitch)")])])