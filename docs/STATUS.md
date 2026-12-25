# Circles — status (25 Dec 2026)

Read first: the guide (https://github.com/enrike/ixi-juce-guide), `CLAUDE.md`, `docs/DECISIONS.md` (the why of everything), then this.
The whole app is `web/index.html`. `README.md` and `docs/screenshot.png` show it to others: keep them up to date. The owner treats it as an experiment: big changes are expected, and parts may be thrown away.

Guide: 3cbcb46 (the guide commit this app is up to date with).

## In progress (25 Dec 2026; go on from here)
`web/` is open again: the owner is still tuning it, so the port waits. When the owner closes it, write the new commit in "Next: the port" and give them `docs/port-prompt.md`, the prompt for that session.
Work branch: **`card-order`** (it contains `pad-look`). Not merged; the owner has not said to.
- **`pad-look`: a designer's icons in the pads.** The owner likes them. Selection stays the blue frame (decided). Pad outline is an option in SETTINGS, Off (decided). The pulse of Sample was made stronger, not yet confirmed.
  If accepted for good: README and screenshots, and the test `kq` (Klang), which fails because it asks for the rules of the old four-sided figure.
- **`card-order`: the cards of the panel can be moved**, by a small bar at the top. The owner: "está guay".
- **Every card folds now** (owner), in the same branch; closed, they still tell what matters. Not yet confirmed by the owner in use.
- Scramble has a fourth button, **Vectors** (asked by the owner), in the same branch. Phones looked at: see DECISIONS.
- **First thing to decide (owner): the name.** Clinamen (no synth or plugin of that name in a quick search), Prise ("plug" in French) or Circles (there is a synth called Circle2). Not a trademark check.
- Next, if the owner says so: one proposal to the guide session, cards that move and fold (the guide now fixes the order of the last three and folds only those). In JUCE: one layout function per card.
- The guide's main is at f60a586; what is new since 3cbcb46 is "Select a pad" in Region, which came from here.

## Branches
- `plate-volume`: the plate that keeps the volume, and all the work up to the freeze of `web/`; merged on 25 Dec 2026 (PR 26). Small corrections of the docs still go here.
- `tests`: the test scripts (`tests/`, see its README), not in `main`.
- `session-presets`: the four presets, merged on 24 Dec 2026; it can be deleted.
- `main`: the main branch (owner, 24 Dec 2026), as in the other apps. Changes reach it by pull request, when the owner says so. The port starts from here, on its own branch.
- `plate`: all its work is in `main`; it can be deleted.
- `pads` (the main branch before) and `circle-synth`: all their work is in `main`; the owner can delete them.
- The guide is changed only by its own session (owner, 24 Dec 2026): from here, propose it to the owner, do not edit it.
- Way of working (owner): one commit per change on the working branch, a new branch only for experiments.

## What it is now (`main`)
- Circle: pan (x), pitch (y), volume (how close another circle is). Square: where the sound goes into the plate; it comes out at the circle. Handle: the circle's direction and speed.
  A circle can also be dragged by its centre while it travels (C + drag when a square covers it).
- Sources per pad: Sample, Lines, Spectral, Breath, Pluck, Klang (from FishTank; heard and approved by the owner, 24 Dec 2026). Panel: PAD (Vol., Mute, Lock, Solo), SOUND SOURCE with the controls of each source,
  PAD CONTROL, MOTION, PLATE, SAMPLING, SESSIONS, SETTINGS (these three fold; in `card-order`, all).
- Four presets in the Session menu (Calm, Rhythm, Melody, Extreme), also in `presets/`. Heard and approved by the owner (24 Dec 2026).
- The plate: the sound goes in at the square and comes out at the circle. The owner notices the squares, and with Solo understands what each place does.
- The levels of the six sources against each other: right, by ear (owner, 25 Dec 2026).
- Size mixes a small plate and a large one, and does not retune them: as gradual as the other controls. Tried and approved by the owner (25 Dec 2026).
- The note of a circle changes when it touches its line (Grid Scale or Harmonic; chosen by the owner, 25 Dec 2026), with a ring. Seen, heard and approved by the owner (25 Dec 2026); the ring is proposed to the guide session.
- The handle is an arrow in a small circle; it turns when the circle bounces. Approved by the owner (25 Dec 2026).
- The slider of Reach is logarithmic: more room for 40 to 200, less for 300 to 600 (asked by the owner, 25 Dec 2026). The default stays at 200 (owner, same day).
- One shape per source, and one control that deforms it; Spectral has lines at its sides. Seen and approved by the owner (25 Dec 2026).
- Pluck's default Repeat, 120 BPM: right (owner, 25 Dec 2026).
- The output limiter: it does not pump (owner, 25 Dec 2026). It is the only one now: the plate keeps its level by itself. In the presets it does not act at all; from about 16 pads at once it does.
- Damp in PLATE, metal .. wood. Approved by the owner (25 Dec 2026).
- Circles can be thrown, and the fast ones are easier to catch. Approved by the owner (25 Dec 2026).
- Pluck and Klang: a thin ring where the circle was, while they still sound. Approved by the owner (24 Dec 2026).
- Background image behind the field (SETTINGS, Image): in the guide. Approved by the owner (24 Dec 2026).
- Sliders pixel by pixel and seven more scales (Pelog with its real tuning), from the guide.
- Messages as in the guide (bottom right, 2.4 s; errors in red, 5 s) and guides in white on a dark field.
- Thin lines of the background image weigh the same all over, as in the guide.
- Per pad: Detune (random pitch), a shape that tells its sound, its colour in the PAD card. PLATE has a Sand switch. Detune heard and approved by the owner (24 Dec 2026).

- PAD and SOUND SOURCE act on the selected pads, or on all (badge ALL PADS in amber) when none is selected; Vol. of several pads keeps the mix.
- Pads come in and go out softly, and a change of source, sample, direction or region no longer clicks (measured, not judged by ear).

## Waiting for the owner
Nothing by ear. The name of the app: the owner is thinking about it (Clinamen, Prise); do not rename until told.

## Next: the port to C++/JUCE (plan of the owner, through the guide session, 25 Dec 2026)
- The questions by ear are closed (25 Dec 2026).
- **`web/` is frozen as the reference at 995d614** (its last change): the port is compared with it. A change to it from now on is told to the owner first, and its commit written here.
- A **new session** does the port, on a branch, and `web/` stays: guide §12 and `templates/` first, then DECISIONS ("Port notes").
  Order: skeleton from the templates; engine, compared by measurements with the web's (same state, same output within a tolerance);
  interface with the common parts; sessions and the four presets; background image; MIDI last. Small builds that can be tried soon.
- The name is not decided. Until it is, keep "Circles", with the name and the codes of the plugin in one place: they cannot change after the first release.
- Each sound source in its own file, with nothing of the rest of the app (they may go to other apps, not decided). The JUCE app opens the web's sessions, which carry the image
  inside (`BackImage::unpack`), and saves its own with the image linked. Not in the port, not decided: global detune, changes to `reset to default`.
- The guide session is `session_01UHj6KeN8Fkw14wf1H3qfT4` (guide §1). A new session of Circles sends it its id first of all.

## To think about (owner)
- **Note, for chords** (25 Dec 2026): what can be done with the Note of the sound sources, since it lets the objects make chords. Only noted: nothing decided nor designed.

## Offered, not asked for
- The anchor, set aside by the owner (25 Dec 2026): the circle orbits its square instead of crossing the whole field. Do not bring it up again; see DECISIONS.
- Klang pads that swap timbre when their circles meet, as FishTank's figures do.
- A few loose grains all over the field, so that the colour map of the plate always shows whole.

## Not started
- MIDI. The JUCE port.

## For the port: the sand
Not measured in JUCE. Keep it as pixels: write a `juce::Image` and draw it once with `lowResamplingQuality`, never a shape per grain. Keep the image at
the physical size of the field, recompute it at most ~16 times a second, and check 125 % and 150 % display scales (uneven grains).

## The guide and the other apps
- In the guide's `main` since 24 Dec 2026: side panel measures (PR 32) and SAMPLING Gain (PR 33).
- Lauki, Slicer, SpinDrum, GrainBox and SHELL were told about the Gain, before it was merged, and asked to change nothing until the owner says so.
  Lauki says it has it in its `main` (PR 29), +1.4 dB for its own output.
- In the guide's `main` too: Mute and Lock in one line (PR 34; Lauki has one per line) and full screen (PR 35; not tried in JUCE, Firefox, Safari or
  macOS). Lauki, Slicer, SpinDrum, GrainBox, StockSynth, SonicPen and SHELL
  were told, and asked to change nothing until the owner says so. Asked SonicPen and SHELL whether they already use the V key.
- In the guide's `main` too: item cards act on the selected items or on all, as here (PR 36). The seven sessions were told: each proposes its change to
  the owner and waits for the OK. SpinDrum: ALL SPINS in place of NEW SPINS (owner).
