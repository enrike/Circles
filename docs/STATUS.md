# Circles — status (24 Dec 2026)

Read first: the guide (https://github.com/enrike/ixi-juce-guide), `CLAUDE.md`, `docs/DECISIONS.md` (the why of everything), then this.
The whole app is `web/index.html`. The owner treats it as an experiment: big changes are expected, and parts may be thrown away.

## Branches
- `plate`: the latest, where work goes on. All of `circle-synth` plus the plate, the sand, Mute and Lock in one line, smaller icons in the
  circles and the help brought up to date.
- `circle-synth`: the line without the plate, up to the Gain of SAMPLING.
- `pads`: the default branch, v0.2.0: samples only, pitch and pan on the square. Nothing of the above is merged into it.
- Still on GitHub, for the owner to delete (deleting from a cloud session is refused with a 403): `circle-pitch-pan`,
  `granular-prototype`, `guide-sync-circle-pan`, `pan-on-square`, `panel-look`, `pitch-labels`, `pulse-volume`, `review-fixes`,
  `sample-controls`, `source-icons`, `source-pulses`: their work is in the three above. `sound-source` (7859f0a) is the only one with
  something of its own: synthesis with pitch and pan on the square.
- Way of working proposed to the owner when the branches were cleaned: one commit per change on the working branch, a new branch only for
  experiments. Not explicitly confirmed; the earlier rule was a branch per change.

## What it is now (branch `plate`)
- Circle: pan (x), pitch (y), volume (how close another circle is). Square: where the pad drives the plate. Handle: the circle's direction and speed.
- Sources per pad: Sample, Lines, Spectral, Breath, Pluck. Panel: PAD (Vol., Mute, Lock), SOUND SOURCE with the controls of each source,
  PAD CONTROL, MOTION, PLATE, SAMPLING, SETTINGS & SESSIONS.

## Waiting for the owner
1. Does the plate stay? If so, `plate` goes into `circle-synth`. Its sound was only measured, never judged by ear here.
2. Do samples stay, or only synthesis?
3. By ear: the levels of the sources, the default Reach (200), Pluck's default Repeat (2 per second), and how much a pure tone jumps when it
   falls right on a resonance of the plate (up to ~16 dB).
4. The anchor, on hold: the circle orbits its square instead of crossing the whole field, so dragging the square moves its zone of pitch and
   pan. With the plate, the same drag would change two things at once.

## Offered, not asked for
- A few loose grains all over the field, so that the colour map of the plate always shows whole.
- Propose Mute and Lock in one line for the guide (Lauki and SpinDrum have one per line).
- With no pad selected, SOUND SOURCE says ALL PADS, but the Sample menu waits for a click on a pad, and Region and Reverse are off.

## Not started
- MIDI. The JUCE port.

## For the port: the sand
Not measured in JUCE. Keep it as pixels: write a `juce::Image` and draw it once with `lowResamplingQuality`, never a shape per grain. Keep the image at
the physical size of the field, recompute it at most ~16 times a second, and check 125 % and 150 % display scales (uneven grains).

## The guide and the other apps
- In the guide's `main` since 24 Dec 2026: side panel measures (PR 32) and SAMPLING Gain (PR 33).
- Lauki, Slicer, SpinDrum, GrainBox and SHELL were told about the Gain, before it was merged, and asked to change nothing until the owner says so.
