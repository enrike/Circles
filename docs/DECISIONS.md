# Circles — decisions

Web prototype (`web/index.html`) of a granular Circles, the reference for the JUCE app.
Shared rules: https://github.com/enrike/ixi-juce-guide

## The idea (v0.1.0 prototype)
- Eight circles = eight granular read heads over one sample. The waveform lies across the field:
  circle x = position in the sample, circle y = pitch (top = +range semitones, bottom = -range).
- Motion as in the original circles.py: a square's offset from the field centre is its circle's
  velocity (`0.3 * offset` per second, the original's `offset/50` px per frame at 15 fps).
  Wrap (head loops over the sample) or bounce (head goes back and forth), Space switches.
- Size as in the original: diameter = 200 - distance to the nearest circle (units, see below).
  Size drives the head: `amp = floor + (1 - floor) * d / 200`; grains per second = density * amp,
  grain gain ∝ amp. Lone circles go quiet, meetings bloom.
- Pan follows x (`stereo` amount). Grain level is normalised by sqrt(density * size).
- Region (Start / Len) as in Slicer (guide §3): the field and the heads cover only the region; grains
  wrap inside it. Session key `clip: {start, end}`; reset to default and new session go back to 0..1.
- SETTINGS & SESSIONS card as in Lauki and Slicer (guide §3): sessions; Vertical Pitch Range + Grid;
  Background swatch | Hide Guides (G). Background stored in the session as `backgroundColor` (Lauki's key).
- Pitch grid as in Lauki and Slicer (guide §3, "Pitch grid"): Off / Cents / Scale / Harmonic, same
  scales and ids, same ruler and lines (G), Pitch min / max (-36..+36, default ±12). Adaptation: the
  circles travel and are never dropped on the pitch axis, so the grid acts on the pitch of the grains,
  not on positions; Cents rounds the sounding pitch to the ruler's tick (10 or 50 cents). The horizontal
  axis labels read START · L / END · R (x is the place in the sample and the pan).

## Port notes (HTML → C++/JUCE)
- `Engine` (inside the `<script type="text/worklet">`) is the future `dsp/Engine`: no DOM, fixed
  pools (8 heads, 512 grains, 1024-point Hann table), xorshift RNG, sample-accurate grain starts.
  It runs on the audio thread and owns the motion (guide §6), so motion works with the editor closed.
- The UI only sends commands (`handle`, `heads`, `params`, `set`) and reads ~60 snapshots/s
  (x, y, d, amp, grains fired) → in JUCE: atomics / a lock-free FIFO + a Timer in the editor.
- Positions are normalised 0..1; distances in units of the field height (600), so circles stay
  round and the original's numbers (200, 50, 56-px centre cross) still make sense (guide §3).
- Motion and proximity are updated once per audio block (128 samples here); in C++ use 32-sample
  sub-blocks as Lauki does.
- Samples are mixed to mono at load. A stereo version would read L/R per grain.
- Sample swap: the worklet just swaps the buffer; in C++ use the spin-lock + graveyard of guide §6.
- Master: 30 ms start/stop fade, volume, tanh soft clip; meters in dBFS with peak hold.

## Deliberate differences from the guide (to confirm with the owner)
- Redraw at 60 fps all the time (guide: 15 fps, 60 while dragging), owner allowed raising it.
  The engine does not depend on the frame rate.
- Space = wrap / bounce (the original's key), not play/stop. Esc stops.
- The ixi logo is embedded in the page as base64 (from ixi-juce-guide `templates/Resources/ixi_logo.png`).
- Browser limits: sessions keep only the sample *name*; samples loaded by the user are not kept
  between visits (only the built-in texture); a plain <select> does not reload when the selected
  session is picked again.
- The worklet is loaded from a `data:` URL so the page works from `file://` (Chrome refuses a
  `blob:` worklet there).

## Ideas not done yet
- Proximity drone (idea 2) as a second mode on the same field.
- Grain direction following the head's direction; grain size by proximity.
