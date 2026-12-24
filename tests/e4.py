p='web/index.html';s=open(p).read()
def r(a,b):
    global s
    assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
r("  #app.nopanel { grid-template-columns:1fr 0 }\n","""  #app.nopanel { grid-template-columns:1fr 0 }
  #app.full { grid-template:1fr / 1fr }
  #app.full > header, #app.full > aside { display:none }
  #fullExit { position:absolute; right:10px; top:10px; z-index:5; display:none }      /* full screen, the pointer near the top */
  #app.full #fullExit.show { display:block }
""")
r('''    <button class="btn icon" id="panelBtn" style="width:104px"></button>
''','''    <button class="btn icon" id="panelBtn" style="width:104px"></button>
    <button class="btn" id="fullBtnTop" title="Only the field, without the top bar and the panel (V or F11). Esc comes back">Full Screen</button>
''')
r('''    <div id="toast"></div>
''','''    <div id="toast"></div>
    <button class="btn" id="fullExit" title="Back to the top bar and the panel (Esc, V or F11)">Exit Full Screen</button>
''')
r("$('panelBtn').onclick =",'''// Full screen: only the field. Where the browser refuses it (or in a plugin window), the field still fills the window.
// Not in the sessions nor kept between visits. The browser leaves its full screen with Esc by itself, and may
// or may not also send the key: `fullLeft` keeps that Esc from stopping the sound.
let full = false, fullLeft = -1e9;
function setFull (v) {
  if (v === full) return;
  full = v; if (!v) fullLeft = performance.now();
  $('app').classList.toggle('full', v); $('fullExit').classList.remove('show');
  if (document.activeElement) document.activeElement.blur();
  if (v) { const q = document.documentElement.requestFullscreen; if (q) q.call(document.documentElement).catch(() => {}); }
  else if (document.fullscreenElement) document.exitFullscreen().catch(() => {});
  requestAnimationFrame(resize);
  if (v) toast('Full screen · Esc or V: back');
}
document.addEventListener('fullscreenchange', () => { if (!document.fullscreenElement) setFull(false); else if (!full) document.exitFullscreen().catch(() => {}); });
$('fullBtnTop').onclick = () => setFull(true);
$('fullExit').onclick = () => setFull(false);
$('field').addEventListener('pointermove', e => { if (full) $('fullExit').classList.toggle('show', !gesture && e.clientY < 60); });
$('field').addEventListener('pointerdown', e => { if (full && e.target !== $('fullExit')) $('fullExit').classList.toggle('show', e.pointerType === 'touch' && e.clientY < 60); });
$('panelBtn').onclick =''')
r("""    else setPlaying(false);
  }
""","""    else if (full) setFull(false);                        // the first Esc only comes back; the next one stops
    else if (performance.now() - fullLeft > 400) setPlaying(false);
  }
  else if (k === 'F11' || k === 'v' || k === 'V') { e.preventDefault(); if (!e.repeat) setFull(!full); }
""")
r("The ixi logo opens www.ixi-audio.net.</li>","The ixi logo opens www.ixi-audio.net.</li>\n    <li><b>Full Screen</b> (<kbd>V</kbd> or <kbd>F11</kbd>) leaves only the field; the mouse, the right-click menu and the keys go on working.\n        <kbd>Esc</kbd> comes back without stopping the sound, as does the button that shows when the pointer is near the top.</li>")
r("<kbd>G</kbd> guides · <kbd>R</kbd>","<kbd>G</kbd> guides · <kbd>V</kbd> / <kbd>F11</kbd> full screen · <kbd>R</kbd>")
r("<kbd>Esc</kbd> close help or menu / stop all","<kbd>Esc</kbd> close help or menu / leave full screen / stop all")
open(p,'w').write(s)
p='docs/DECISIONS.md';s=open(p).read()
r("## Side panel drawn as in the other apps",'''## Full screen (Dec 2026, asked by the owner to try it; if it stays, it goes to the guide for every app)
- Hides the top bar and the panel; only the field is left. Mouse, menus, keys and toasts go on; the guides keep their own key (G).
- Button in the top bar, after Hide Panel; keys V (used by none of Lauki, Slicer, SpinDrum, GrainBox, StockSynth) and F11 (macOS keeps it for itself).
- Esc closes a menu or Help first, then leaves full screen, and only the next one stops the sound: leaving must not cut a performance. The
  browser leaves on Esc by itself, whatever is open. A toast says how to leave on entering; a button shows with the pointer near the top.
- Not saved: the app always opens with its controls. If the browser refuses, the field fills the window (as a plugin would do).
- The field's proportions change, so distances between circles, and with them their volume, may change a little, as with Hide Panel.

## Side panel drawn as in the other apps''')
open(p,'w').write(s)
p='docs/STATUS.md';s=open(p).read()
r("\n## Offered, not asked for","5. Full screen (V, F11), on trial here: if the owner likes it, propose it for the guide, on its own branch.\n\n## Offered, not asked for")
open(p,'w').write(s)
