# Clinamen — decisions

Called Circles until 26 Dec 2026 (last section): the older sections say Circles.

Web prototype (`web/index.html`), the reference for the JUCE app. Where things stand and what is pending: `docs/STATUS.md`. Branch `pads` (v0.2.0) holds the
pads version described first; branch `granular-prototype` (v0.1.0) holds the granular one, kept below.
Shared rules: https://github.com/enrike/ixi-juce-guide

## Variant: the circle plays (branch `circle-pitch-pan`, Dec 2026, asked by the owner to try it)
Where it differs from the pads version below; not merged, `pads` keeps pitch and pan on the square.
- Pitch = the circle's y (Pitch Range), pan = the circle's x (equal power). Volume as before: `d / reach`.
- The square's place does not change pitch, pan or volume; it holds the handle (later, on branch `plate`, it drives the plate: last section). No snap, guides or label while it is dragged.
- The circles are never dropped on the pitch axis, so the Grid rounds the sounding pitch (as the granular version,
  guide §3): Off glides, Cents rounds to the ruler's tick (`centsStep`, 10 or 50, sent by the UI), Scale / Harmonic
  step through their notes.
- The pad's left / right gains are smoothed (~20 ms): a circle wrapping from side to side does not click. A wrap from
  top to bottom jumps from one end of the Pitch Range to the other; Bounce avoids it.
- Selection mark (owner, Dec 2026): the square has the guide's frame (§3), and the centre of its circle the same mark, round: a 1 px blue ring 3 px out with a
  1 px white one inside. The circle of a selected pad is found at once, and it is drawn on top of the others.
- A circle can be taken by hand, also while it travels (owner, Dec 2026; before, only its handle steered it): by its centre, 16 px around the icon (more when it travels: "Throwing a circle"), as the
  circles are big and cover each other. It waits under the pointer (Freeze or not), and when it is let go it goes on with its direction and speed.
  The engine glides to the pointer in ~15 ms (`held`, `tx`, `ty`), so the pitch has no steps. The circles of the selected pads move together; Lock stops it.
  Squares and handles are on top; with C down the circles are, to take one out from under its square, where they start. Not Alt: Linux desktops use Alt+drag.
- Joined with the sound sources (branch `circle-synth`, owner, Dec 2026): synthesis takes its pitch and pan from the circle too, so Glide
  acts all the time, a string is plucked at the pitch its circle has at that moment, and the bands of Spectral / Breath
  move with it. In "Sound sources" below, "the square's height" is here the circle's.

## The idea (v0.2.0, branch `pads`): every box is a looping pad
- Every square is a Lauki pad with its own sample. Unlike Lauki, pads are never triggered: while the
  transport plays, every pad loops its region all the time. The circles do the mixing.
- Square position = Lauki's: x = pan (-1..1, equal power), y = pitch (Pitch Range, ±12 default,
  snapped by the grid). It no longer moves the circle.
  Tried and dropped (owner, Dec 2026): pan from the circle's x. It breaks with every other app, where an item's
  own place sets its pan.
- Each square has a handle (a dot on a stalk) that sets its circle's velocity, the local version of the
  original's "offset from the centre": direction = angle, speed = 0.6 x (length - 20) units/s, length
  20..100 units (20 = on the ring = still), times the global Speed. Until Dec 2026 the default handles reproduced
  the original start (away from the centre, 0.3 x offset); now only sessions saved without handles do. Moving a handle resets the bounce direction.
- Global Reach (MOTION, 40..600 units, default 200 as the original): diameter = reach - nearest distance,
  volume = d / reach.
- Circle size (reach - distance to the nearest circle) = pad volume: `gain = vol(dB) * d / reach`, smoothed
  (~20 ms). No circle, no sound (owner): there is no floor level in this version. Muted pads go to 0. The playhead of a Sample pad moves all the time while Circles
  plays, also when the pad is silent or muted (owner, Dec 2026; before, it waited), so a pad comes in wherever its loop is. With Reverse it goes from right to left.
- Dragging a square moves it at once (no Move mode); it snaps on y with the grid (Lauki's snapNormY),
  with dashed guides and the formatPitch · formatPan label. Locked pads do not move (toast).
- Scale / Harmonic also quantise every pad's sounding pitch (Lauki); Off / Cents leave it as placed.
  Axis labels L (-1.0) / R (+1.0) as in Lauki.
- Numbered pitch references always in view (shared rule from SpinDrum, Dec 2026): `pitchLabelStepCents`
  picks the widest step of 12, 6, 3, 1 or 0.5 semitones leaving 3 labels inside the field (16 px margin),
  else 10 cents ("+4.5 st"). Off / Cents: on a full line; Scale / Harmonic: on a short tick at the left.
- PAD card as Lauki's, adapted: sample menu, Load Sample(s) | delete | delete all, Region (Start / End) per
  pad with Full (as Lauki's trim), Vol. -60..+6 dB (default -1.4), Reverse /
  Mute / Lock. No Loop and no Retrigger (always looping). Right-click menu: see `guide-sync` below.
- Every circle starts still, the handle at zero (owner, Dec 2026): New Pad (before, a random slow speed) and the start pads, also after
  "new session" and "reset to default" (before, the original's start). Their handles point away from the centre.
- A handle has its pad's colour only while its circle moves (owner, Dec 2026: "off" was not clear). At zero: a grey dot with a bar, no stalk.
  With a speed but held by Freeze or Speed 0: grey, the stalk broken, so that the direction and speed still show.
- A pad added while it plays (New Pad, Clone, a session) comes in softly (owner, Dec 2026: "it sounds like a pluck"): its circle grows from nothing in 0.8 s,
  and so does what it adds to the circles it meets. Before, it was at full level in ~20 ms and the plate rang with it. Not when stopped.
- A removed pad (Kill, another session) fades out (~0.1 s) before its slot is free; cut at once, it clicked. A new pad in the same slot waits in `next`
  until then (C++: a second record per slot, no allocation).
- Changes that would cut the wave of a sounding pad wait in `hold` while it fades out (10 ms), then it comes in again (8 ms, both rounded): another source or sample,
  Reverse, a region that leaves the playhead out. Everything else in the message applies at once. A deleted sample leaves the engine's memory when no
  pad sounds with it any more.
- PAD CONTROL (owner, Dec 2026): New Pad | Clone, which make pads; Reset Positions | Kill and Scramble (Pads, Circles, Both), which act on what the card's
  badge says: PAD #1, 3 PADS or, with none selected, ALL PADS in amber. Locked pads stay in place. Clone needs selected pads (cloning all made no sense).
  Kill on all because none is selected asks "Sure?" (3 s; clicks less than 0.6 s apart do not count, so killing pads one after another never ends in all of
  them). Del only removes selected pads. No Stop All here: pads do not stop one by one, and Stop in the top bar does it.
- Scramble is three buttons (owner, Dec 2026): Pads (squares), Circles, Both (each to its own place; not "All", which reads as every pad). Words as Slicer's SCRAMBLE section, whose
  buttons say only what they move; Lauki has one button, first called "Randomise Loc". Scrambling the squares no longer turns a bouncing circle.
- Scramble always draws from the whole field, also with pads selected (owner, Dec 2026). Lauki keeps a selection inside the area it
  covers, and that area shrinks every time (8 pads: 80 x 80 % of the field to 11 x 2 % in ten times).
  Up to 32 pads. Empty pads (dashed) take the last sample chosen when clicked; a loaded or sampled
  sound is armed for the next pad clicked.
- SAMPLING as Lauki's (sources Input / Circles output / Input + Circles output, Start at with ~10 ms
  pre-roll, 1-minute limit, rec-NNN.wav, Into selected). Recordings are mixed to mono like every sample.
- SAMPLING folds (owner, Dec 2026): sampling is done now and then and the panel is long. Also tried, a floating card opened from a button of the top bar: it
  covered PAD and SOUND SOURCE, and the bar had no room for the button in narrow windows; the owner chose this one. A click on its title line opens or closes it, with a triangle; closed, the line keeps the meter and the state badge.
  Closed at first, then as it was left (kept in the browser, not in the sessions). R samples in both cases and does not open it.
- SESSIONS and SETTINGS are two cards, and they fold too (owner, Dec 2026; in the guide too). Closed, SESSIONS shows the session's name and SETTINGS
  the grid when it is not Off, because it changes what sounds. SAMPLING and SESSIONS start closed, SETTINGS open: grid and range are used while playing.
  "reset to default" went to SETTINGS: it resets the settings and the layout, not the sessions.
- SAMPLING Gain (owner, Dec 2026, branch `sampling-gain`; the other apps have none): -24..+24 dB, one value per source, before the meter
  and Start at. A pad plays its sample 12.4 dB lower (pan law and headroom -9, pad -1.4, Main Vol -1.9), so each time the output was
  sampled again it came back that much quieter: Circles output and Input + Circles output start at +12.4 dB, Input at 0.
- Loop crossfade (5 ms equal power, at most 10 % of the region; per pad since Dec 2026, see "Sound sources") and, in SETTINGS, Pad animation as in Lauki,
  but only the red playhead: Lauki's colour fill over each cycle showed the same thing, owner dropped it.
  Sessions schema 2 (`mode: "pads"`): samples by name, pads with position, handle (`ha` radians, `hm` units),
  circle position and direction, volDb, reverse, muted, locked, trim; missing samples link by name.
- Six built-in loopable sounds (drone, plucks, wind, bells, pulse, glass) on 8 pads in a cluster.
- Not done: MIDI (nothing to trigger; could map notes to mute/unmute later), per-pad loop crossfade length.

## Brought in line with the guide (Dec 2026, branch `guide-sync`)
- Top bar: the ixi logo (20 px) is the only link to the site; Play blue / Stop green with icons (78 px); Hide Panel
  with icon and text (104 px); button colours as `IxiUiKit.h` (Sure? rose, guides hidden amber).
- Rec WAV: `circles_YYYY_MM_DD_HH_MM_SS.wav`, "Recording to ..." / "Recording saved to ..." toasts, no icon but the
  blinking dot. Browser limit: it goes to the downloads folder, when the recording stops (app: `~/Music/Circles`).
- Texts: "Pitch Range", `-12 to +12 st`, "— Choose or import audio —" with an empty library or an empty pad.
- Region (Start / End) as `templates/ui/RegionEditor.h`: a click outside the band moves the nearest edge, a
  double-click anywhere resets, In / Dur / Out. Kept from before: the pad's red playhead over the waveform.
- Right-click menu at mouse up, with the common items and words (mute, reverse sound, import sound…, sound ▸, copy
  sound to ▸), then lock position, clone pad, delete pad, then stop / play and freeze circles (copy all to ▸ since 26 Dec 2026, last section). Adaptations: the
  header also shows the pitch and pan (as Lauki); there is no "pause all", the transport is Play / Stop and
  freeze circles stops the motion only. PAD CONTROL keeps Lauki's words (Clone, Kill).
- Right-button drag from pad to pad copies the sound (sample, region, reverse; also a missing sample's name). The
  selection rule, ring, dotted line and toasts are the guide's. Ctrl + drag on a Mac, so there Ctrl + click
  no longer adds to the selection (Shift and Cmd do).
- Audio dropped on a pad goes to that pad (or its selection); more files go to the library only. Anywhere else as
  before. The pads that get a loaded file are fixed when the load starts. Browser limit: before the drop only the
  file types are known, not the names.

## Full screen (Dec 2026, asked by the owner to try it; if it stays, it goes to the guide for every app)
- Hides the top bar and the panel; only the field is left. Mouse, menus, keys and toasts go on; the guides keep their own key (G).
- Button in the top bar, after Hide Panel; keys V (used by none of Lauki, Slicer, SpinDrum, GrainBox, StockSynth) and F11 (macOS keeps it for itself). Under 810 px the bar has no room and hides the engine badge; the buttons stay (guide §3).
- Esc closes a menu or Help first, then leaves full screen; it never stops the sound (last section). The
  browser leaves on Esc by itself, whatever is open. A toast says how to leave on entering; a button shows with the pointer near the top.
- Not saved: the app always opens with its controls. If the browser refuses, the field fills the window (as a plugin would do).
- The field's proportions change, so distances between circles, and with them their volume, may change a little, as with Hide Panel.

## Side panel drawn as in the other apps (Dec 2026, branch `panel-look`)
- Controls as `IxiUiKit.h`: two-segment switches (OFF white, only ON has colour: Reverse violet, Mute slate, Lock
  rose, Bounce green, Freeze and Into selected blue, the two switches of SETTINGS dark), combos, 4 px sliders, pill
  badges, cards (`#cfd4dc`, radius 4), 10 px titles. New Pad dark, Kill danger (Lauki); Sample danger,
  "Waiting... (R to cancel)" while it waits; dark level meter in SAMPLING.
- Measures of Lauki and SpinDrum: 6 px between cards, card padding 8 (10 at the sides), buttons 24, menus 22, sliders and
  switches 20, titles 14 + 6. One gap of 5 px between the widgets of a card, separators included. The common blocks
  (session rows, region, pitch range) keep their own inner spacing. Width 25 % of the window, 300 to 350 px.
- The page has a style for each row type (`.row`, `.row.menus`, `.row.btns`, `.stack`): no margins on single widgets.

## Sound sources: synthesis besides samples (Dec 2026, branch `sound-source`)
- Owner: synthesis in place of samples, as SonicPen, with a copy of its SOUND SOURCE card; samples stay as one more option.
  The card is Sample | Lines | Spectral | Breath | Pluck | Klang, after the PAD card.
- Samples and synthesis both stay (owner, Dec 2026): a sample is one more sound source among the others.
- **Per pad** (owner, Dec 2026; SonicPen has one source for the whole score): it changes the selected pads, or all of them when none is
  selected (as Scramble); the badge says which, and when it is every pad it turns solid amber, ALL PADS
  (owner, Dec 2026: it has to be much more visible; the whole card in amber was tried and was not needed: only the badge). The Sample menu and Reverse do the same (owner, Dec 2026); only Region needs a
  selected pad, as each pad has its own waveform. None selected and different samples: the menu shows none, so that any choice applies. A pad that is given a sample goes back to Sample.
- The PAD card works the same (owner, Dec 2026): PAD #1, 3 PADS or ALL PADS, the badge in amber when it is every pad; with none selected, Vol., Mute and Lock act on all.
  With more than one pad: Vol. is the loudest and the others keep their difference in dB (a touch must not flatten the mix; the mix comes back after
  going down to -60 dB, until something else changes a volume); double-click sends all to -1.4 dB. A switch (also Reverse and Loop crossfade) lights
  neither side when the pads differ. The badges (LOOPING, MUTED...) and the sound's name are only for one pad.
- **Note** (new, C1..C6, default A3): a sample has its own pitch, an oscillator does not. It is what the pad plays at 0 st; the
  square's height, Pitch Range and Grid work on it as on a sample. Eight start pads: A minor pentatonic, A2..C5.
- The engine is SonicPen's (`SonicEngine`: tables, string model, glide and shimmer curves). What its drawing did, here:
  - Lines: one voice per pad (there: one per stroke). Breath and Spectral: a window (raised cosine) around the pad's pitch
    over the same three frequency grids, at most 16 bands: Continuous 0.375 st apart, +/-3 st; Scale notes up to +/-12 st, with
    the Scale of SETTINGS; Harmonic series of the lowest pitch of the range. Rows enter and leave at zero level.
  - Pluck: there every new mark is plucked. Here, while the pad's circle meets another one, Repeat times (default 120 BPM),
    or once per meeting, at the closest point (Repeat all the way left). The circle's size at that moment is the
    strength, and the string rings on after they part. Mute, Stop and Kill silence it. 32 strings shared by all the pads.
- **The shape of a pad tells its sound** (owner, Dec 2026, chosen on a sheet of drawings): `padShape`. Sample: square with the wave of its region in place of the
  icon, not mirrored with Reverse (the playhead goes back; a small arrow says it). Lines: a gentle sine above and below (1 to 2.2 px), straight sides, deeper with Tone
  (tried and dropped, owner: 20 small teeth all around, untidy; one wave from sine to saw, odd); its pulse is the same outline opening. Spectral: smooth, or steps (Bands); since 25 Dec 2026, lines out of its sides (below).
  Breath: dots, scattered by Shimmer. Pluck: a pick, sharper with Brightness. Klang: the figures of FishTank, made as in its code (`klangFigure`):
  one quadrilateral with a random flip, skew and angle per pad, always irregular, with no right angle (owner). Partials turns it (Harmonic moved its skew until 25 Dec 2026; it was not noticed). Only
  the number inside, and the same figure as its icon, in place of a bell. Dropped: a side per partial; evened by Harmonic; stretched. Not size (volume is in the circle) nor colour (it ties square and circle). The border keeps the state, the selection
  frame stays a square and moves out where the shape does (3 to 7 px). The area to click is still the 24 px square. A dot goes round once per blow of
  Repeat, only while the pad is being struck and with Pad animation on. Shapes are cached paths, made again when a value changes.
- The PAD card shows the colour of the selected pad (owner, Dec 2026): a 14 px square before its title; with two or three, a narrower one per colour; none
  with more (owner: it says nothing then) nor for ALL PADS. Not the badge itself: amber is also the colour of a pad and would read as ALL PADS.
- Handle stalks: 1 px, with no white line around (owner, Dec 2026; before, 2 px on a white 4).
- The lines of the pulses around the pads: 1 px as well (owner, Dec 2026; before, up to 2). How hard a blow was still shows in the opacity and size of its ring.
- **Detune** (owner, Dec 2026), per pad, every source: a random microtonal detune, 0 (default) to +-100 cents, after the Grid, so the notes of a scale
  leave their place too. A new one at every blow (Pluck, Klang) and at every loop (Sample); Lines, Spectral and Breath have no notes, so they wander (a new
  target every 0.3-1.2 s, 0.15 s glide). Spectral and Breath have their bands at fixed pitches, so the whole bank moves. The circle does not move. A struck
  Klang takes the new pitch at once. Session key `detune` (cents). First tried up to +-12 st and before the Grid; not what the owner meant. Then up to +-25 ct:
  hardly heard (owner), as chance seldom reaches the maximum.
- **Klang** (owner, Dec 2026), the sixth source, after FishTank (https://github.com/enrike/FishTank): a struck object, a bank of 2-12 partials that die on their own.
  - From FishTank: the partials (1, 1.43, 2.14, 2.76...), Harmonic between them and 1, 2, 3..., high partials die first, a harder blow is brighter, and
    the slow swell of its proximity sound, here the Attack knob (2 ms to 1.5 s). Not brought: figures that swap timbre when they collide (an idea for later).
  - Repeat, of Pluck and Klang, is in BPM (owner, Dec 2026; before, blows per second): once, then 20 to 720 BPM, the slider in equal ratios. Per pad, without
    a global tempo: only these two sources would use it. Our own addition: SonicPen has no Repeat. The engine and the sessions keep blows per second.
  - Sync, per pad, of Pluck and Klang (owner, Dec 2026): the pads with it on strike on the multiples of their own period from one clock, the samples since
    Play, so equal BPMs stay together and different ones make polyrhythms, also after their circles part and meet again. Off (default) each pad counts from
    its meeting. A switch, not a "sync now" button: that would be lost at the next meeting. Session key `sync` (0 / 1).
  - Struck as Pluck is, but once per meeting by default, as in FishTank (Repeat has its own value, `blows`). With still circles that is one blow and silence.
  - One fixed bank per pad (12 x phase, frequency, level), no voices: a new blow adds to what still rings, up to 1.5 times one blow, without a jump in phase.
    It follows the height of its circle while it rings (35 ms). About two thirds of the CPU of Spectral.
  - Once per meeting (also Pluck): it strikes when the circles part or when they have been still for 0.15 s; before, circles that met and stayed never sounded.
  - Drawn as two outlines of the pad's figure per blow, as FishTank's pulses; its icon is that figure.
- One icon per source (owner, Dec 2026, branch `source-icons`: hard to tell which pad had which sound): bars, a sine, rows, grains and a
  dying vibration, drawn from the same paths on the pad (under its number), in the centre of its circle (in place of the
  small red ring; 14 px, made smaller by the owner) and on the buttons of the card. The colour still tells which circle belongs to which pad.
  The buttons are 39 px high (icon over name); what each source is went from a line of text to their tooltips.
- Every sounding pad pulses, each source its own way (owner, Dec 2026, branch `source-pulses`; before, only Pluck did, at every pluck):
  Sample = bars around the square that follow the real level at the playhead (from the stored peaks); Lines = wavy rings, faster
  the higher it plays; Spectral = rows leaving up and down; Breath = grains; Pluck = its ring, as before. Size and opacity
  follow how loud the pad is, its circle times its Vol. (`pulseSize`); Pluck's ring, how hard that pluck was. Drawn by the UI only; the engine sends nothing new. Pad animation turns it off.
- Not brought: "vivid colour adds grain and reed" (there is no colour that means anything here), PITCH and SPACE (tone filter, echo, reverb).
- What belongs to samples (Sample menu, Load Sample(s) | delete | delete all, Region, Reverse) shows only on a pad whose source is Sample
  (owner, Dec 2026), and in the SOUND SOURCE card, under the buttons, as the controls of every other source (owner, Dec 2026, branch
  `sample-in-source`; unlike Lauki's PAD card). The PAD card is always Vol., Mute, Lock (Mute and Lock share a line, owner; one per line in Lauki; SpinDrum has no Lock). Also hidden there: reverse, import sound and sound in the right-click menu. Files dropped on any pad still give it a sample.
- Loop crossfade is per pad and sits under Reverse with the other sample controls, not in SETTINGS (owner, Dec 2026; Lauki has one switch
  there for every pad, all of them samples). Off by default; copied and cloned with the sound. Sessions: `loopXfade` in each pad; older ones
  had it in `settings`, and it goes to all their pads.
- Levels set so that Lines, Spectral and Breath have the RMS of the built-in samples (about -22 dB at full circle). All six right by ear (owner, 25 Dec 2026), with
  the plate at 50 %: Sample -20.6 dB, Lines -22.2, Spectral -22.7, Breath -22.9, Klang -23.7, Pluck -27.1 (the highest peaks, -10.8).
- Sessions: per pad `source`, `note`, `tone`, `glide`, `bands`, `shimmer`, `ringTime`, `bright`, `rate`; without `source` it is a sample, so older
  sessions sound as before. A fresh start and "new session" give Lines (there are no empty pads then).

## The granular idea (v0.1.0, branch `granular-prototype`)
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
- SETTINGS & SESSIONS as in Lauki and Slicer (guide §3; two cards since Dec 2026): sessions; Pitch Range + Grid;
  Background swatch | Hide Guides (G). Background stored in the session as `backgroundColor` (Lauki's key).
- Pitch grid as in Lauki and Slicer (guide §3, "Pitch grid"): Off / Cents / Scale / Harmonic, same
  scales and ids, same ruler and lines (G), Pitch min / max (-36..+36, default ±12). Adaptation: the
  circles travel and are never dropped on the pitch axis, so the grid acts on the pitch of the grains,
  not on positions; Cents rounds the sounding pitch to the ruler's tick (10 or 50 cents). The horizontal
  axis labels read START · L / END · R (x is the place in the sample and the pan).

## Port notes (HTML → C++/JUCE)
- Pads version: `Engine` holds 32 pad slots (fixed pool), each with sample id, region, reverse, mute,
  volume, playhead, 8 ms rounded start envelope and the smoothed circle gain; `Sampler` is Lauki's
  SampleRecorder simplified. The node has one input for the sampling source, never sent to the output.
  Commands: `pad` (slot + changed fields), `sample` / `unsample`, `params`, `set`, `sampler*`, `rec`.
  Snapshot per pad: x, y, d, gain, phase, starts, sx, sy, in one Float32Array reused by the engine
  (no allocation per snapshot).
- From Slicer v0.4.1's review: the UI redraws the field, the meters and the region only when something
  changed (nothing while stopped and frozen); per-frame drawing allocates nothing; the master gain ramps
  per sample only while it moves; files over 30 minutes (or 2 GB) are refused with a toast, decode and
  memory failures too; a drag cut from outside (H, Esc, Help, the window losing focus) ends cleanly
  (JUCE: endChangeGesture for each gesture begun).
- `Engine` (inside the `<script type="text/worklet">`) is the future `dsp/Engine`: no DOM, fixed pools (32 pads; `Synth` 16 bands per pad and 32 strings; `Plate` 40 modes per pad;
  the output `Limiter` 3 ms), its own xorshift random numbers. The scales, the grid and the shapes of the plate are in `<script id="pitchgrid">`, shared with the UI.
  It runs on the audio thread and owns the motion (guide §6), so motion works with the editor closed.
- The UI only sends commands (the list above) and reads ~60 snapshots/s, `SNAP` = 9 floats per pad: x, y, d, gain, phase, starts, sx, sy, line (the note held, NaN in a pad that is not active)
  → in JUCE: atomics / a lock-free FIFO + a Timer in the editor. **Inside the engine never NaN for "not yet"**: one silenced the whole app (25 Dec 2026).
- JS counts in doubles, except what is stored in a `Float32Array`: keep each one's type, so that the outputs can be compared.
- To compare the two engines: `lib.js` (branch `tests`) runs the web's in Node. Same session, same blocks, same random seeds; what is random by design (Detune, Shimmer, Breath) by level and spectrum.
- The limiter delays the output 3 ms: report it as latency.
- The drawings of the pads may change after the port (owner, 25 Dec 2026): keep `padShape`, `SRC_ICONS` and `drawPulse` together in one file of their own, that takes the values of a pad and gives paths, with nothing of the
  engine, the sessions or the mouse (the area to click is always the 24 px square). Then a new drawing touches only that file.
- Positions are normalised 0..1; distances in units of the field height (600), so circles stay
  round and the original's numbers (200, 50, 56-px centre cross) still make sense (guide §3).
- Motion and proximity are updated once per audio block (128 samples here); in C++ use 32-sample
  sub-blocks as Lauki does.
- Samples are mixed to mono at load. A stereo version would read L/R per grain.
- Sample swap: the worklet just swaps the buffer; in C++ use the spin-lock + graveyard of guide §6.
- Master: 30 ms start/stop fade, volume, limiter (`Limiter`; until Dec 2026 a `tanh` soft clip); meters in dBFS with peak hold.

## Deliberate differences from the guide
The first three were accepted by the owner on 24 Dec 2026.
- Redraw at 60 fps all the time (guide: 15 fps, 60 while dragging): frame time is for the C++ version.
  The engine does not depend on the frame rate.
- Space = wrap / bounce (the original's key), not play/stop. Only the Stop button (and "stop" in the right-click menu) stops; Esc did until 26 Dec 2026.
- No MIDI in the prototype: it is for the JUCE version.
- The ixi logo is embedded in the page as base64 (from ixi-juce-guide `templates/Resources/ixi_logo.png`).
- Browser limits: sessions keep only the sample *name*; samples loaded by the user are not kept
  between visits (only the built-in texture).
- The worklet is loaded from a `data:` URL so the page works from `file://` (Chrome refuses a
  `blob:` worklet there).

## Ideas not done yet
- Proximity drone (idea 2) as a second mode on the same field.
- Grain direction following the head's direction; grain size by proximity.

## The field is a plate (Dec 2026, branch `plate`, an experiment)
- Owner: the place of the squares should do something to the sound, after the source, so that it works on sources so different. Chosen
  among a resonating plate, echoes between pads, a map of effects and a reverb by distance. The circle says what sounds
  (pitch, pan, volume); the square, how the plate answers.
- One plate for all the pads: 40 modes, each a resonator (fixed arrays; `Plate` in the engine). Shapes of a square plate with free
  edges (Chladni), pitch as m^2 + n^2. The place of a square is its weight on every mode; total weight the same everywhere,
  so moving it changes the timbre more than the level. The plate is slightly uneven (`plateShape`): a perfect square would sound the
  same in eight places.
- PLATE card: Amount (dry to only plate; off = nothing of it runs), Size (lowest mode 220..24 Hz; since 25 Dec 2026, 101..33), Ring (0.08..8 s). Default 50 %.
  Sessions saved before it load with Amount off. The plate's output is soft-limited: a tone right on a mode gains up to ~16 dB.
- (Until the plate that keeps the volume; it has no limiter since.) Its limiter lowers the volume instead of bending the wave (owner, Dec 2026: "sometimes it distorts a little"). It was a `tanh` on the wave; now the
  same curve is a gain that follows the peaks of both channels (15 ms up, 600 ms down). Plate only, 8 pads, what is not the clean sound
  (median of 100 ms windows): Sample, Lines, Spectral and Breath from 5-24 % to 0.3-2.5 %; 0.4 to 2.5 dB quieter (RMS) in dense passages.
- The same at the output (owner, Dec 2026): `Limiter` in place of `tanh`. Nothing is touched under -1 dBFS; over it the volume goes down 3 ms before
  the peak and comes back in ~400 ms. The app is 3 ms later (for a plugin: report it as latency).
- It rings on after a pad stops or is muted; Stop silences it. It is heard through two fixed pickups, so its stereo does not follow the
  pan of the circles; the dry part does.
- The sand on the field gathers where the ringing modes stand still, weighted by acceleration as real sand. Its own switch, Sand, in PLATE (owner, Dec 2026; before, it went with Pad animation, now only for the pads). Kept with the app, not in sessions.
  Whole pixels, no smoothing, and faint (27 % opaque): it is the background (owner). Its colour is what the plate does at that place (owner asked for colours by effect): the mean pitch
  of the modes a square there wakes, red (low) to violet (high), eight colours with the same area each. It does not change with Size.
- 32 pads: 9 % of a core without it, 16 % with it (Node, one thread).

## Presets (Dec 2026)
The four of the guide (§5 "Presets"): `presets/1 Calm.json`, `2 Rhythm.json`, `3 Melody.json`, `4 Extreme.json`, and the same four inside the page
(`<script id="presets">`, checked to be equal). Only synthetic sources, so they sound with nothing loaded.
- *Calm*: slow Lines, a Breath and a Spectral that come and go, and two Klangs that ring long. *Rhythm*: Pluck and Klang with Sync at 120 BPM and its
  multiples and fractions (240, 180, 90, 60, 30), in a small pitch range and a wide Reach so that the pulse holds. *Melody*: Plucks that climb and fall along the major
  pentatonic over two low Lines. *Extreme*: 18 fast pads, all the sources, up to 100 ct of Detune, 5 octaves and the plate at 85 %.
- 70 s of each through the engine: peaks from -7.9 to -3.6 dBFS. Extreme is about 5 to 7 dB louder than the others, on purpose.
- A file without `samples` is a preset: the library, the sample and region of each pad and the **background image** stay. A new pad takes the last sample, for when
  its source is changed to Sample. The guide did not say what to do with the image: proposed there.
- The state keeps the names of the removed presets (`removedPresets`) and the name of the selected session, no longer its number.
- Picking the selected session again reloads it, as in the guide. A `<select>` tells nothing then, so while its list is open it has nothing selected.

## A ring for what still sounds (Dec 2026)
A Pluck or Klang goes on sounding after its circle has gone (up to 10 s, and with a slow Attack it is loudest then), which looked like a fault. A 1 px ring in
the pad's colour, at the place of its circle, shows it: as wide as the sound is loud (reach / 2 * level^0.7, never less than 11 px), it shrinks and fades with it.
Only while it is wider than the circle itself, so it adds nothing when the circles meet. UI only; it stays with Pad animation off, because it tells what sounds.

## Sliders closer together (Dec 2026)
Two slider rows in a row are 21 px apart instead of 25 (20 px rows, 1 px gap); the other gaps of a card stay at 5 px. Owner's request; in the guide (§3, side panel measures).

## Background image (Dec 2026)
Owner's idea for every app, first here and now in the guide (§3), to play over a score, a map or a photo. UI only, nothing in the sound.
- SETTINGS, Image: Load Image / its name, × to remove; Amount (35 % at first, so that pads and guides read well) over the background colour; Fit: Stretch
  (default) or Crop. Also dropped on the window, on a pad too: it is always the background. Audio and .json as before.
- Stretch by default because the places of the pads are relative to the field: each one stays on the same point of the image when the window changes.
- Under the sand, the guides and the circles; also in full screen; G does not hide it. One cached layer, never scaled per frame.
- Sessions carry a copy (`image`: name, id, amount, fit, data), up to 1600 px and 600 000 characters, JPEG or PNG when it is transparent: the file opens whole
  anywhere. In JUCE a path is possible, but a copy travels better. In the browser the images are kept apart from the state (about 5 MB for all).
- `reset to default` and `new session` remove it, as they do with the background colour.

## Sliders pixel by pixel (Dec 2026)
As in the guide (§3): every pixel of a slider gives its own value (`step="any"`), and the number shown is rounded. They keep a step only where it is
natural: Note, Partials, Pitch Range (semitones) and Repeat (whole BPM, so that pads with Sync keep the same tempo).

## Seven more scales (Dec 2026)
Phrygian, Spanish, Harmonic minor, Pelog, Iwato, Bhairav and Diminished, at the end of the list, as in the guide (§3) and its `PitchGrid.h`. Pelog has notes
between semitones (1.2, 2.7, 6.7, 7.85), so the snap and the lines go through the notes of the scale (`forEachScaleNote`; `inScale` is gone). Checked: the old
scales snap as before, and in Pelog the line, the label and the sound agree. With the Scale grid, a pitch that is not a multiple of 10 cents shows two decimals.

## Errors in red (Dec 2026)
As in the guide (§3): a message about something that could not be done or found is red and stays 5 s, and a normal one does not cover it for 2.4 s.
Here: audio or input that does not start, files and images that cannot be read, missing samples of a session, files that are not sessions of Circles, and
no room in the browser for an image. "Nothing recorded", locked pads and the like stay grey.

## Messages, swatch and guides as in the guide (Dec 2026)
Found on reading the whole guide against the page. Messages: bottom right of the field, 2.4 s, bold (`Toast.h`); they were at the top in the middle, 3.2 s.
The swatch of Background: 28 px. The guides go white on a dark field, by the colour and the image together (`fieldDark`): on a black field they could hardly be seen.

## Thin lines of the background image (Dec 2026)
As in the guide (§3): the picture is scaled by averaging all that each pixel covers (`resample`, as `BackImage.h`), when it is loaded and when it is fitted to the
field. With the browser's own scaling the lines of a 4000 px score came out from 0.53 to 0.92 of ink; now 0.54 to 0.62. It takes about 60 ms, only when the
picture, the size of the field or the fit change: `fitCache` keeps it, so Amount and Background move smoothly. Copies already inside sessions are as they were.

## The plate keeps the volume (Dec 2026, asked by the owner)
"The volume of each pad depends on how close its circle is to another circle, not on its height." With the plate it did not hold: two Breath pads with their circles
together changed 16 dB from bottom to top (a note on a mode, or between two), and the square changed the level (up to 16 dB) more than the timbre (2 dB).
- Every pad now rings **its own copy** of the plate (`Plate.pad`), so its power with and without the plate can be compared and made equal (`dry`, `out`, `gain`;
  0.15 s for held notes, 0.35 s for struck ones and samples, at most +12 dB). Shared, one gain could not be right for all of them. While the pad is silent the gain stays, so
  what still rings dies by itself. Measured: height 1 dB (Pluck 4, 3 of them its own), square under 1 dB, and the distance works as without the plate.
- **Pan** too: at Amount 100 % the circle did not pan at all (two fixed pickups for the sum of the pads). Now each pad's plate has its circle's pan.
- **The square is heard whatever the note**: resonators only let through what the source has, and Lines, Spectral and Breath have little. So a pad also rubs the plate where it
  is: a noise with the envelope of the pad, darker than white, that wakes the modes of that place (`RUB`, 45 % of what the plate gives). Timbre between places: 7 dB instead of 2.
- CPU of one core: 8 pads 8 % (4 before), 32 pads 33 % (14 before), four modes per pass. In C++ this loop vectorises well.
- Low notes still seem quieter on small speakers, with or without the plate: they cannot give 55 Hz.

## The anchor, set aside (25 Dec 2026)
The idea: the circle orbits its square instead of crossing the whole field, so dragging the square moves its zone of pitch and pan. Owner: forget it for now, the plate
and how it works are enough. With the plate, the same drag would also change two things at once. Not in the port.

## In at the square, out at the circle (25 Dec 2026)
The owner asked for a mode where circle and square both interact with the plate, and liked this one, to be judged by ear. Before, the sound of a pad went in at its square and was always
heard at the same two points of the plate. Now it is heard where its circle is (`listen`), with the same total weight everywhere, and then with the pan of the circle. So the
circle, that moves by itself, changes the timbre as it travels. No switch: both always take part (one can be added if it is missed).
- One ear per circle. Two, a little apart, were tried: a mode loud in one and still in the other moved the sound to a side, and the pan no longer followed the circle.
- The weights of the ear glide sample by sample: unlike the square's, no resonator smooths them. While a pad is silent its ear stays where it was.
- The place of the square is cubed (`s * s * s`, same total weight): few modes, clearly. With all 40 a little, six pads together sounded alike anywhere.
- **The rub goes from 45 % to 10 %**, and is measured against the sound of the pad, no longer against what the plate gives (it fed itself, and a sound after a Pluck that had died away came in with a
  burst). It covered the notes: the owner found that "the grid does not work" with the plate. The grid was right (state, engine and menu agree after Play, Stop, presets and a reload), but with a
  Line at Amount 100 % and low Size and Ring only 59 % of the power was on its note; at the default values, 73 % -> 94 % now. At 100 % with low Size and Ring it is still 60 %: a small, short plate lets little of a low note through.
- Measured, 6 pads of mixed sources, circles moving, all the squares dragged together (third-octaves, same half seconds): 1.9 -> 2.5 dB at Amount 50 %, 2.6 -> 3.2 dB at 100 %, 2.0 -> 2.8 dB at 100 % with
  Size and Ring at 10 %; and it stands out more from the noise of the rub (0.2-0.5 dB, it was 0.4-0.8). The level of the group changes 0.4 dB at most (it was 1.6 to 4.1). The timbre over 8 s without touching
  anything: 2.6 -> 3.6-3.9 dB.
- **By ear** (owner, before this change): dragging the squares is noticed well with Amount at the top and the other values low. These measurements did not show that (2.0 dB there, less than with
  the default values), so they do not say by themselves what is heard: judge the plate by ear.
- **Heard by the owner** (25 Dec 2026): with several pads and the default values, dragging the squares is noticed now.
- Dropped: a switch Square | Circle (one or the other). Not tried: the place of the square setting Size and Ring.
- CPU of one core, 32 pads: 43 %, against 42 % before in the same test (it varies between runs).

## Throwing a circle (25 Dec 2026, idea of the owner, tried and approved)
A circle let go while the hand moves goes on in that direction, the faster the hand the faster. The throw sets the **handle** of its square, so there is one velocity only, it shows and it is saved.
- What counts is the last 80 ms before the button is up. Under 60 units per second it is no throw: the circle keeps the direction and speed it had, as before.
- 1200 units per second of the hand are the longest handle, in proportion below. A hand is much faster than any circle (48 units per second at Speed 1x), and at its speed the pitch and the volume would
  be a blur: so it is scaled, and the range of the handle stays.
- Selected circles are thrown together, all the same way. Lock, Freeze, Bounce and Speed as always. A drag cut from outside (Esc, Help, the window losing focus) throws nothing.
- UI only: the engine only gets the new handle.
- **Catching**: the area to take a circle was 16 px around its centre. It grows with its speed, 0.3 s of its way more, up to 40 px. Squares and handles still come first.

## Solo (25 Dec 2026, asked for by the owner)
"At least two always sound": with one circle alone there is no volume, so a pad could not be judged by itself. A switch Solo in the PAD card, on a line of its own: only the selected pads are heard.
- It follows the selection: a click on another square or circle, and that one is heard. With none selected, all. Not a state of each pad: that would be a second Mute to look after.
- The other circles go on and count for the volume, so the pad sounds as it does among the rest. Mute wins over Solo and does not change. The pads that are not heard are drawn in grey, without the stroke of Mute.
- UI only: to the engine they are muted (`unheard`, `syncSolo`). What rings in their plate dies by itself.
- Not saved; a session, a preset, `new session` and `reset to default` turn it off, or only their first pad would be heard. No key. No other app has a Solo: proposed to the guide session.
- Tried by the owner (25 Dec 2026): with it, what the place of a square does is understood.

## The presets stay as they are with the new plate (25 Dec 2026)
In a preset the owner hardly heard some places of the squares, and others a lot. Measured: moving one square changes the whole 0.5 dB (Calm), 1.0 (Rhythm), 0.8 (Melody), because their Amounts are 30 to
40 %; at 70 %, 1.6 to 1.9. One pad alone (Lines, Amount 100 %), two places a tenth of the field apart: from under 2 dB to over 11, so the plate is uneven. Offered: Amount 70 % in the three. Owner: leave them.
- Known, and left too: against the plate they were made with, Extreme is 8 dB quieter (the plate no longer makes it louder) and Rhythm 2; the others the same. So Extreme is no longer the loudest.
- In reserve, not agreed: the place of the square setting Size and Ring of its copy of the plate, which would change evenly.

## Damp: what the plate is made of (25 Dec 2026, heard and approved by the owner)
The owner wondered whether the plate needs something more, "like decay". Ring already is the decay; what was fixed is how much sooner the high resonances die than the low ones. A slider Damp after Ring:
metal to the left, wood to the right. In the middle (default) it is exactly the plate there was, so sessions without the key `plateDamp`, and the presets, sound as before (checked: no difference at all).
- Two powers of the pitch of each mode (`tune`): how soon it dies (`dies`, -0.4 .. 1) and how loud it is driven (`dark`, -0.7 .. 0.9). The lowest mode does not change. The highest one rings 2 s, 0.45 or 0.01
  with Ring in the middle.
- Tried first, only the time: from end to end it changed 0.6 to 1.4 dB with six pads, because the plate drives short modes harder to keep them even. With the loudness too: Lines 3.1 dB at Amount 50 %, 4.0 at
  100 %; Breath 2.2 and 4.0; Pluck 4.8 and 11; mixed 2.0 and 3.8. The level changes at most 1.6 dB (Pluck), 0.5 in the held ones.

## Stronger colour inside the pads (25 Dec 2026, asked by the owner)
The inside of a pad was its colour at 35 % over white, and looked washed out; now 65 % (owner, on a sheet with 35, 65 and 100 %). At 100 % the number and the icon, dark, are hard to read on blue, violet and
crimson. Muted pads, and the ones that Solo leaves out, stay at 15 %, so they stand out more.

## Size, half its range (25 Dec 2026, asked by the owner)
"Size has too much effect; it eats everything else." Measured with six mixed pads at Amount 100 %: a tenth of the slider changes the timbre 2.6 dB; Ring 0.5, Damp 0.6, the squares moved a tenth 2.0. It moves the
40 resonances at once, over 3.2 octaves. The slider now goes from 101 to 33 Hz (`PLATE_SIZES`, 0.35 .. 0.85 of the stored value): a tenth 1.9 dB, end to end 5.5 (it was 7.1); Lines and Breath, about half.
- The four presets fit in it exactly, so they sound the same. The stored value and the engine do not change; a session saved outside the range opens at the nearest end.
- Not taken: a third (87 .. 42 Hz; a tenth 1.5 dB), which would change Rhythm, Melody and Extreme.

## Size, gentler: the low modes move, the high ones hardly (25 Dec 2026, chosen by the owner)
Halving the range was not it: "it is not the range, it is how much it changes, like a wet/dry all the way to wet". All 40 resonances moved together, so after a small move none was where it had been and it was
another plate. Now each mode moves by the power `1 / sqrt(q)` of what the lowest one moves (`PLATE_HOME`, `tune`; q = its pitch over the lowest): the body changes and the top stays. Six mixed pads, Amount 100 %:
a tenth of Size 1.9 -> 1.0 dB (the squares moved a tenth, 2.0; Ring, 0.5), end to end 5.5 -> 2.8. The level stays within 0.5 dB.
- With Size in the middle nothing changes. The presets change their timbre and not their level (0.3 dB at most): Melody 0.8 dB, Rhythm 1.2, Calm 1.4, Extreme 3.6. The owner knew it when choosing.
- Tried: moving only one mode in two (a tenth 1.3), in three (0.6, but the ends sound the same) or in four (0.8).
- The range stays at 101 .. 33 Hz.

## Size mixes two plates and does not retune them (25 Dec 2026, tried and approved by the owner)
The gentler Size (above) was still too much: "five pixels and the change is dramatic, nothing like the other controls". Measured that way, three still notes (Lines) at Amount 100 %, harmonic by harmonic, 5 px of each
slider: Size 1.0 to 1.8 dB (up to 3.1), Amount 0.3, Ring 0.2, Damp 0.1. The earlier measures (six pads, third-octaves, a tenth of the slider) hid it. Reason: 5 px were half a semitone, and the resonances
are narrow, so notes went in and out of them. **To judge a control: 5 px, still notes, harmonic by harmonic.**
- Now there are two plates, the odd modes tuned as a small one (101 Hz) and the even ones as a large one (33 Hz); Size crossfades them (equal power, never below 3 %) and no resonance moves. 5 px: 0.3 dB (up
  to 0.5); end to end 7.2. The level over Size changes 0.1 dB. No more CPU: the same 40 modes.
- This replaces "Size, gentler" and the glide of its pitch. The stored value is the same (0.35 .. 0.85); the slider reads 0 .. 100 %, and the default (0.5) reads 30 %.
- The plate sounds somewhat different everywhere. The presets (level within 0.4 dB): Calm 0.7 dB of timbre, Melody 0.9, Rhythm 2.1, Extreme 3.9. The owner knew it when approving.
- Side effect: Damp from end to end now changes the level of a Pluck up to 2.1 dB (it was 1.6).
- Tried too: fixed resonances with Size tilting them from low to high (0.5 dB, but 16 from end to end, and much like Damp).

## A ring when a circle changes note (25 Dec 2026, asked by the owner)
With the Grid on, nothing showed when a circle reached another note. Now its centre fills with the colour of the pad and a ring opens from it (420 ms, as the ring of the pads), larger and stronger the louder the
pad sounds. The size of the circle is not touched: it is the volume.
- Only with Scale and Harmonic. Off slides, and the steps of Cents are too small and too many. Not when muted, left out by Solo or silent. Pad animation turns it off.
- It opens on the line of the note (see below) and stays there while the circle goes on, also for Pluck and Klang, which play it at their next blow; at first it waited for the blow, and pulsed in the middle of nowhere.
- Drawn by the UI from the engine's snapshot (`showNote`). Not in Lauki, Slicer nor SpinDrum: proposed to the guide session.

## The note changes on its line (25 Dec 2026, chosen and approved by the owner)
The owner saw the rings "in the middle of nowhere, or on dashed lines". They were right in time: the pitch was the nearest note, so it changed half way between two lines (Pentatonic 0 -> 2 at 1, 4 -> 7 at 5.5).
Now a circle takes a note when it touches its line (the solid ones) and keeps it until it touches another (`travelPitch`, `gridLine`), as if the lines were strings: what is seen and what is heard agree.
- Between two lines it plays the last one it touched, so the note depends on where it comes from. It turns back: the same note until the line below. Without a note yet (a new pad), or after a jump of more than
  half the field (Wrap), the nearest one. Several lines in one step: the last.
- Scale and Harmonic only; Off and Cents as before. The engine keeps it (`line`, once per block in `move`) and sends it in the snapshot (`SNAP` = 9), so that the UI shows the note that plays.
- **Different from Lauki**, which has the same Grid with the nearest note: its pads do not travel. The presets play the same notes, each a little later than before.
- A bug of its first version, found by the owner: a pad added while it plays (New session, a preset) sounded for one block without a line, and that NaN silenced the whole app until reload. Now a pad takes its
  line as soon as it comes in (`takeLine` in `setPad`), never NaN in the engine. **For the port: no NaN as "not yet" in anything that reaches the sound.**

## The handle is an arrow in a circle (25 Dec 2026, asked and approved by the owner)
The dot at the end of the stalk did not say that the circle goes that way. Now it carries a white arrow, in the colour of the pad, 11 px across (13 while dragged; the dot was 10). Tried at 18 ("too big"), 13 ("even a
bit smaller") and 11. The arrow points where the circle goes at that moment: in Bounce it turns with every bounce (`sx`, `sy`), and the stalk stays where it was put.
- Not taken: a loose arrow without its circle (it does not look like something to grab); a white ring with a coloured arrow (the same as the centres of the circles). Still circles keep the grey dot with a bar.

## The slider of Reach, even in ratio (25 Dec 2026, asked by the owner)
"From 300 to 600 it hardly changes." Measured, 8 circles placed at random: mean level -18 dB at 40, -11 at 100, -6 at 200, -4 at 300, -2 at 600; circles sounding at once: 8, 40, 84, 97 and 100 %. The slider is now
logarithmic (`REACH_SCALE`): 40 to 200 takes 59 % of it (it was 29) and 300 to 600, 26 % (it was 54). The values do not change, so the presets and the sessions sound the same.
- The top stays: with 3 circles it still adds 4 dB from 300 to 600, and Rhythm uses 460.
- The default stays at 200, as the original (owner, 25 Dec 2026; offered 120, with which half of 8 scattered circles sound at once instead of 84 %).

## Sync stays off by default (owner, 25 Dec 2026)
In a new session all the Plucks strike together, because they met at the same moment, not because they are synced: a circle taken away by hand and brought back starts to count at its new meeting, and is out of time.
It is what Sync is for (checked: with it on, the pad comes back on the common beat). Offered to have it on for new Pluck and Klang pads; owner: leave it off.

## No pad is selected when a session opens (25 Dec 2026, asked by the owner)
Nor when the app opens, after a preset or after New session: before, pad 1 was. The PAD and SOUND SOURCE cards then act on every pad (amber ALL PADS) until one is chosen, and Region waits for one.
- **Different from Lauki**, which opens with a pad selected: there the panel needs one; here "none" already means "all".
- Region needs a selected pad, and with none it was only grey: the owner thought it was broken. Now it says **"Select a pad"** in place of the waveform (25 Dec 2026).

## The output limiter, by ear (25 Dec 2026)
The owner: it does not pump; "perhaps a bit harsher, hard to know, since the change of volume changes how it is perceived". Measured: with Melody and Extreme at full Vol., Reach 400 and Amount 70 % or more, the peaks
stay at -5 dBFS and the limiter (-1 dBFS) never acts; 8 pads of Lines or synced Pluck, neither; 16 synced Plucks, 2 dB; 32 pads of Lines, 5; 32 synced Klangs, 8. So it was not the limiter.
- What did change is Extreme: with the new plate its part over 2 kHz is -10 dB of the whole, with the plate of `main` -18 (the old one made the lows boom, 7 dB louder). Heard blind at the same loudness, the owner:
  the new one is more metallic, with more resonances; the old one darker; not clearly harsher.
- **To compare two versions: the same passage, the same loudness, switching while it plays, without saying which is which.**
- Extreme stays as it is (owner, 25 Dec 2026): the owner found the old plate "sweeter", so a sweeter Extreme was made (lower notes, less brightness, 4 dB less over 2 kHz) and heard blind against it, same loudness: the owner chose the one of now.

## One shape per source, one control that deforms it (owner, 25 Dec 2026)
The owner: why do some controls change the shape of a pad and others not, and why has Spectral three shapes and Breath, with the same controls, one? There was no rule. Now there is:
- The shape says which source it is, always the same one. **One control per source deforms it, little by little**: Lines Tone, Spectral and Breath Shimmer, Pluck Brightness, Klang Partials. A Sample shows its wave.
  The rest is read in the panel: at 24 px, everything at once would say nothing.
- Spectral: the owner did not like its two stepped shapes. Of four options on a sheet (wavy sides, bars, spikes, a soft irregular outline), **spikes**: lines out of both sides, more uneven with Shimmer. Breath is noise and
  has dots; Spectral is frequencies and has lines: each like its icon. Its pulse, rows that leave above and below, is thinner, moves, and never leaves by the sides, so the two are not confused, not even in a green pad (the lines of the sides are green while it sounds, as every border).
- Klang: only Partials turns the figure of FishTank.
- To choose a drawing: a sheet with all the cases together, at real size too.

## A designer's icons in the pads (branch `pad-look`, 25 Dec 2026; approved by the owner on 26 Dec 2026)
From the sheet of a designer friend of the owner: flat solid colour, compact shapes, the number beside the pad, a new palette, and what is drawn inside in white or dark, whichever reads best on the colour.
- The rule of one control per source stays: Lines Tone, Spectral and Breath Shimmer, Pluck Brightness, Klang Partials; a Sample shows its wave, in four bars.
- Recalculated on the new outlines: pulses, rings, the dot of Repeat, selection frame, where the handle leaves the pad. The number is on the right, a little lower or higher when the handle goes out that way
  (on the left it fell on the number of the next pad when they are close together); on the left only at the end of the field.
- No green border: the pulses tell that a pad sounds, and a still ring of its colour with Pad animation Off.
- Not as in the sheet: the selection stays a blue frame (guide §3), and the circles keep their icon in the centre and their dashed line.
- Outline: none, or 1 px as an option (owner): Pad outline in SETTINGS, Off by default; the app remembers it, not the session, as Pad animation.
- The rules of the old figure of Klang (four different sides, no right angle) are gone: it is an irregular pentagon, another one in each pad, that Partials turns.
- The pulse of Sample was the weakest one (owner): thin bars on the four sides, as long as the raw level of the file, often low. Now its four bars go out up and down, as thick as inside the pad,
  as far as the pulses of the others, and the level is taken against the peak of its region. They leave the sides free for the number.

## Cards that can be moved, and all of them fold (owner, 25 Dec 2026; branch `card-order`)
The owner's idea: the user puts the cards of the panel in the order they like.
- Dragged by a small bar at the top, in the centre, the same in every card (owner). First it was the whole title line: some cards showed a hand and others, whose title also opens them, a finger,
  and it began too far inside. The bar can be caught from the gap above the card. A blue line shows where it falls, the panel scrolls at its ends, Esc cancels. The title line does only what it did. A double-click on the bar opens or closes the card too (owner).
- The app remembers the order, not the sessions. "reset to default" brings the original one back.
- **For later versions**: each card has a fixed name, and only an order other than the one of the app is saved. A new card goes after the one it follows in the app, a name that no longer exists is left out:
  no change of the cards can break a saved order.
- Against the guide as it is now (SAMPLING, SESSIONS, SETTINGS always the last ones): it would become the order they start with. To propose to the guide session when the owner says so.
- **Every card folds** (owner), not only SAMPLING, SESSIONS and SETTINGS: who orders the panel also wants to close what they do not use, and all the cards look the same. The first time they are as before: SAMPLING and SESSIONS closed, the rest open.
  Closed, the title line still tells what matters: PAD its number, colour and source; SOUND SOURCE and PAD CONTROL the pads they act on; MOTION the speed, or Frozen; PLATE its Amount, or Off. "reset to default" opens the ones that are open the first time, and closes none.

## Scramble: Vectors (owner, 25 Dec 2026)
A random direction and speed for each circle, for the selected pads or all of them; locked pads stay, as with the other three. Speeds from 8 to 75 % of the longest handle: over that, the circles only flash by.
"Both" goes on meaning pads and circles: the places, not the movement.

## Phones (looked at on 25 Dec 2026, emulated; nothing changed)
A tablet on its side works by touch. A phone does not: the panel takes 300 px, in portrait it leaves 90 for the field, and the button that hides it is off the top bar, which a finger cannot scroll.
Without the panel the field does fit. The least to do, if it is ever wanted: start without the panel in narrow windows and a short top bar with Play and the panel button.

## The name: Clinamen (owner, 26 Dec 2026)
The small swerve that, for Lucretius, makes the atoms meet: here the circles travel by themselves and sound when they meet. Not taken: Prise (says little of the app, a common word), Circles (Circle2 is a synth).
- What is seen says Clinamen, and so do the new sessions (`"app"`), the presets and the names of the files (`clinamen-...json`, `clinamen_...wav`). The circles are still circles.
- **Sessions that say `"app": "Circles"` open as always** (`ourApp`), in the JUCE app too. The keys of the browser's storage (`circles.pads.*`) and the worklet keep the old word: nobody sees it, and nothing kept is lost.
- Others with the name, found on the web: *clinamen*, a well-known sound installation by Celeste Boursier-Mougenot (porcelain bowls that drift and ring when they meet), and small programs made after it; a generative
  audiovisual instrument for the browser, GeoffreyDjof/clinamen on GitHub; several records. No commercial synth or plugin found. No trademark register was looked at: to do before the first public version.

## Esc never stops the sound (owner, 26 Dec 2026; common rule, guide §3)
Pressed by mistake it would leave a concert in silence. Each press does one thing, the first that applies: cancels a drag (also of a card), closes the menu or Help, leaves full screen, clears the selection; else nothing.
Held down it counts once. After the browser leaves its full screen by itself, an Esc in the next 400 ms does nothing, so that the same press does not clear the selection too. There are no text boxes here.
With the mouse down on a control of the panel it does nothing: without the selection, that control would act on every pad.
- With Solo on, clearing the selection lets all the pads be heard again, as clicking on the empty field does.
- No key stops the sound now (Space is wrap / bounce): only Stop in the top bar and "stop" in the right-click menu. No key for it (owner, 26 Dec 2026).

## Panel and Full Screen, only the icon (owner, 26 Dec 2026; common rule, guide §3)
The last two buttons of the top bar, 32 px wide, with the drawings of `IxiUiKit.h`; the right part of the panel icon is filled while the panel is shown. Tooltips and `aria-label` say what they do; Help says "the panel button" and "the full screen button".

## Copy sound and copy all (owner, 26 Dec 2026; common rule, guide §3)
- *Copy sound*: the sample, its region, Reverse and Loop crossfade; only from a pad with a sample. Before, it took the synthesis settings and the Detune along.
- *Copy all*: the source with every setting, the volume, and the direction and speed of the circle. The other pad keeps its place, number, Mute, Lock and selection. On a pad without a sample, the only one of the two.
- **The circle of the other pad stays where it is**, as its square does (owner, 26 Dec 2026): on the same point both circles would be one, at full volume.
- Right-button drag: the sound; with Shift, all. A label by the pointer says which, live, and what it says at the release counts. Firefox opens its own menu with Shift + right button: there, press Shift once the drag has started (not tried).
- "stop all sounds" is now "stop" / "play", the same as the button of the top bar.

## The port to JUCE: the plan and where the code comes from (owner, 26 Dec 2026; branch `juce-port`)
Plan approved by the owner on 26 Dec 2026, with these three points:
- **The engine always works in blocks of 128**, as the web, whatever the host asks for (`Engine::QUANTUM`; the "Port notes" said 32). What is left over waits for the next call, so the output is
  the same with any block size, it can be compared with the web's sample by sample, and nothing is delayed. Risk: with a very small block in the host, the work comes in peaks. To be measured
  with the plate (stage 2c).
- **The code of the plugin, `Clnm`, is provisional**: without one it does not build. Ask the owner before the first public version. Name and codes: only at the top of `CMakeLists.txt`
  (the CI and packaging scripts carry the name too).
- **MIDI**: it is declared as an instrument with a MIDI input, not used yet, as SpinDrum.

Decided on the way:
- It opens **playing**, as the other apps (the web opens stopped because the browser does not let it sound without a click). A plugin that opened stopped would be silent in its song. Told to the owner; the web
  is the reference, so it can still be changed.
- The master is a parameter in dB, -60 to +6 as in the other apps, and starts at -1.9 dB, the web's 0.8. The web only reaches 0 dB. It moves softly (15 ms, guide §6); the web's jumps.
- The input bus exists already, for SAMPLING: it is never heard, nor in a bypass.

Where each file comes from. Templates: guide 9ef1b94. SpinDrum: `main` c8419f5.

| File | From |
|---|---|
| `plugin/Source/ixi/*`, `scripts/run-gui-tests.sh`, `screenshot.sh`, `tsan-build.sh` | templates, unchanged |
| `StandaloneApp.cpp`, `scripts/asan-build.sh`, `.github/workflows/build.yml`, `packaging/macos-sign.sh`, `docs/macos-signing.md` | templates, with the name (and the input unmuted) |
| `CMakeLists.txt`, `.gitignore` | SpinDrum, adapted |
| `PluginProcessor.*` | SpinDrum: buses, bypass, state. Without tempo, host sync, recorder nor Rec WAV; a mono output is mixed in pieces, so a block bigger than announced sounds too (there it is silent) |
| `ui/TopBar.*` | SpinDrum: Play, meters, Vol. The rest comes with what it opens. The master box is 6 px wider: there the value of Vol touches its right side |
| `PluginEditor.*`, `Model.h`, `ui/FieldComponent.*` | new, small; to be replaced in stages 3 and 4 |
| `dsp/Engine.*`, `dsp/BuiltInSounds.h` | new, from `web/index.html` (213b879) |
| `tests/host_tests.cpp` | SpinDrum, without its Sync. The host sends its parameter changes with the next block (LV2): a test that sets a state right after them must run a block before |
| `tests/engine_tests.cpp`, `tests/plugin_tests.cpp` | new |

Seen in the web, copied as it is and to be decided by the owner: **a loop leaves out the last sample of its region** (`pos >= b - 1` goes back to `a`), so the built-in sounds, made to loop exactly, take a
step twice as big at each turn. Hardly heard.

## Stage 2a of the port: the engine with Sample (26 Dec 2026; branch `juce-port`)
Plan approved by the owner the same day.
- **Compared with the web's by its own output**: `plugin/tests/web/make-reference.js` runs the frozen engine in Node through twelve scenes and saves the sound and the state of the pads. The C++ one gives **the same samples, bit by bit**,
  on Linux (GCC, x86-64), also with everything changing at random at 44.1, 48 and 96 kHz. The test allows 1e-6 (-120 dBFS), because `sin`, `cos` and `pow` may be rounded in another way on Windows and macOS. Checked that it notices small changes:
  a time 0.5 % longer or a thousandth of a semitone make it fail.
- **Files**: `Engine` (pads, motion, Sample), `EngineControl` (the message thread's side), `Commands.h` (orders and queue), `Grid.h`, `Limiter.h`, `Random.h`, `BuiltInSounds.h`. Queue, status in atomics and samples freed later, as in SpinDrum.
- **A full queue loses nothing** (as when no audio runs): the changes of each pad wait joined in one. SpinDrum's drops them; there the state goes in tables, here it goes in the orders.
- **Samples by a unique id**, never by their address. A removed one is freed when no pad sounds with it: the engine says when.
- **`PitchGrid.h` is the guide's, unchanged.** In `Grid.h`, what it does not have: the note taken when the circle touches its line, and Cents acting on the pitch that sounds (in the other apps it does not).
- **Latency**: the limiter's window is 3 ms but the sound comes out one sample less late: 131, 143 and 287 samples at 44.1, 48 and 96 kHz. That is what the host is told.
- **When the host starts again** (another rate, its transport) the pads and circles stay where they are, and what waited for a fade comes at once. The web never does this.
- **The shape of the field** changes the distances, so also the volumes, as in the web: the size of the window is heard. With the editor closed, the last one stays (4:3 if it was never opened). Not kept in the state yet: stage 4.
- As in the web, the circles go on travelling while it is stopped.

## Stage 2b of the port: Lines, Spectral, Breath, Pluck and Klang (26 Dec 2026; branch `juce-port`)
Plan approved by the owner the same day.
- **The same samples as the web's, bit by bit** (Linux, GCC, x86-64), in eleven new scenes: one per source, the changes between them, two at the ends of the range, and the six at random at 44.1, 48 and 96 kHz. The twelve of 2a give the
  same bytes as before. What is random (Breath, Shimmer, Detune, the noise of a string) is compared by samples too, not only by level and spectrum: the web takes every number from one series, so the C++ asks in the same order.
  **Whoever adds something that takes random numbers to the engine changes what comes after it**: give it its own `Random`.
- Checked that the scenes notice small changes, about twenty made on purpose. The limits (the highest partial, the longest string) are only reached at some rates: hence the two scenes at the ends of the range.
- **Files**, in `dsp/sources/`: each source in its own, one voice of one pad (Pluck: the 32 strings of all), with numbers in and a buffer out, nothing of pads nor of the engine. Shared: `Tables.h` (sine, reed, pitch of a note), `Bands.h`
  (Spectral and Breath: in the web a pad has one bank for both, and goes on from it when it changes) and `Blows.h` (when Pluck and Klang are struck). `Random.h` is outside, the engine's.
- **From SonicPen** (`main` 2cfe533, `SonicEngine`): the shape of it, the tables and the string. The sums are the web's: SonicPen counts in `float` where the web does in `double`.
- What all share stays in `Engine::synthPad`: volume by distance, pan, soft in and out, Detune. They work in pieces of 32 inside the 128, as in the web.
- One thing more than in the web: a band of Breath never advances a whole cycle per sample. In the web that would read outside the table (NaN), but only under about 28 kHz with everything at its highest; from 44.1 kHz on it cannot happen.
- `Status::phase` is, for Pluck and Klang, how far the next blow of Repeat is (-1: none is coming), as in the web's snapshot.
- CPU of the engine alone in this container, 32 pads of one source, all sounding, at 48 / 96 kHz: Sample 1.0 / 1.9 % of a core, Lines 1.6 / 3.1, Pluck 1.9 / 4.3, Klang 6.2 / 12.2, Spectral 9.0 / 17.9, Breath 11.9 / 20.0.
- The app opens with the six sources in its eight provisional pads, so that they can be heard before there is a panel (stage 3).

## Stage 2c of the port: the plate (26 Dec 2026; branch `juce-port`)
Plan approved by the owner the same day; done in the session of 2b, whose commits were not on GitHub (the owner did not want them pushed yet).
- **The same samples as the web's, bit by bit** (Linux, GCC, x86-64), in six new scenes, always with several pads: squares dragged, the four settings from end to end, what rings after its pad, and everything at random at 44.1, 48 and
  96 kHz. Compared too: how much each mode rings, the gain that keeps the volume and the rub of each pad. Twelve small changes made on purpose were all noticed.
- **Files**: `dsp/PlateShapes.h` (the modes and their shapes, also for the drawing of the sand) and `dsp/Plate.*` (the resonators), with nothing of the engine. A pad has its square, `hx, hy`; the settings are `EngineParams::plate`.
  `Status::plate` says how much each mode rings, for the sand.
- **The volume and the pan stay** with the plate at 50 %, in four places of the square and heights of the circle: Sample 0.8 dB, Lines 1.2, Pluck 1.3, Breath 1.6 at most; the pan, nothing.
- **CPU** of the engine in this container, a shared machine whose numbers move a lot: 32 pads of the six sources with the plate, 16 to 30 % of a core at 48 kHz and 30 to 40 % (once 57) at 96. The loop of the resonators is written
  so that both GCC and Clang do it fast: the first version took half as much again with GCC.
- **The peaks of small blocks** (the risk of working in pieces of 128): with 32 pads a piece takes about 0.45 ms. A host with blocks of 64 at 48 kHz gives 1.3 ms, enough; with 32, 0.67 ms, tight; with 32 at 96 kHz, 0.33 ms: not enough
  for 32 pads, enough for 8. Nothing changed for it; a way out, if it is ever needed: work one piece ahead, at the cost of 2.7 ms of latency.
- The app opens with the plate at 50 %, as the web's, and the squares of the eight provisional pads spread over it. Fixed until its card comes (stage 3b).

## Stage 3a of the port: the field (26 Dec 2026; branch `juce-port`)
Done right after 2c, as the owner asked to go on without questions; these choices are still to be seen by the owner.
- **Drawn as the web's**: every shape, with its control from one end to the other, and every state (selected, locked, muted, reversed, empty), on one sheet beside the web's at 2x: the same, but for tenths of a pixel in the numbers.
  `clinamen_plugin_tests <folder>` saves that sheet (`sheet.png`).
- **Files**: `ui/PadDrawing.*` (shapes, icons and pulses: values in, paths out, so that a new drawing touches only that file), `ui/Sand.*`, `ui/Guides.*`, `ui/FieldComponent.*` (painting and mouse), `Model.*` (pads, selection, library, copies).
  From SpinDrum 53d59bd: the structure of the model and the field, the reading of audio files in the background, the keys of the editor and `ui/HeldKeys.h`. From the templates: `ixi/ui/Toast.h`, unchanged.
- **Frames**: 15 per second and 60 while dragging, as the guide says (the web, 60 always). Nothing is painted when nothing changes. 32 pads that sound, with the sand: 6 to 9 ms a frame at 1280 x 756 and 18 to 25 ms at twice as many pixels, in
  this container and without a graphics card. Background, guides and sand are one opaque layer, and the dotted lines one path each: before, it took three times as long.
- **Only what changes goes to the engine.**
- **With no audio running** (no sound card, a host that is stopped) the circles do not travel, but they can be moved by hand and have their size, as the web does before its first sound.
- **Squares that cover each other**: the click takes the one that is seen on top, so first the selected ones, as SpinDrum. The web goes by number only.
- **Esc during a drag** leaves things where they are, without a throw and without copying, as the web. SpinDrum takes them back to where they were.
- **Keys** here: Esc, Delete, C (circles first), F (freeze), G (guides), Space (wrap / bounce, as in the web; not Play). V and H come with what they open.
- **Audio files**: from the menu ("import sound...") or dropped. On a pad, it and its selection get the first one; elsewhere, the selected pads. In the web, one file dropped elsewhere also waits for the next pad that is clicked,
  and several go to the empty pads: with the library row, stage 3b. A file with the name of another one takes its place, as in the web.
- **The menu has no way yet to choose a source that is not Sample**: that is the panel's, as in the web.
- It still opens with the eight provisional pads, not with the web's (eight still pads with Lines, close together), until there is a panel to change them.

## Stage 3b of the port: the panel, the top bar and the help (26 Dec 2026; branch `juce-port`)
Plan approved by the owner on 26 Dec 2026.
- **Parameters of the host** (thirteen, with the names and ids of the other apps where they have them): Master Volume, Speed, Reach, Bounce (Edges), Freeze, Plate Amount, Size, Ring and Damp, Pitch Range Min and Max, Pitch Grid, Scale.
  What belongs to a pad is not one. Damp was missing in the plan shown to the owner; it is there because it is one more setting of the plate, in the web too. Reach goes even in ratio, also for the host. A pad's own settings: never a parameter each (32 pads).
  Guides, sand, background, pad animation and outline are not either: they are not heard.
- **Files**: `ui/Card.*` (a card, its rows and their measures), `ui/CardStack.*` (order, bars, blue line, scroll), `ui/PanelCards.*` (the six cards), `ui/HelpOverlay.*`. From SpinDrum 53d59bd: the top bar, the help's window, full screen and the measures and texts
  of the rows. From the templates (ba097c8): `ixi/ui/RegionEditor.h`, unchanged. `Card` and `CardStack` know nothing of Clinamen: they are what may go to the guide's templates (the guide session noted the idea; proposed for when they have been used for a while).
- **A new card**: a class with `rows()` (what it shows, from top to bottom) and `sync()`, and one line in `ClinamenEditor::addCards`. Its name (`pad`, `src`, `ctl`, `motion`, `plate`, `set`; later `smp`, `sess`) is what the saved order knows: never change it.
- **The six cards of the web but SAMPLING and SESSIONS**, and without the Image row: no empty cards nor buttons that do nothing (owner). The help leaves them out too.
- **Compared with the web side by side**, the panel with each source: the same rows and heights (1 or 2 px of difference: the guide's 24 px per row of switches, the web has 25). The sliders begin a little further in, as in every JUCE app of ixi.
- **What the app remembers** (`Model::toValueTree`, inside the plugin's state, so per instance in a host): the panel shown or not, the cards that are open, their order (only when it is not the one of the app), guides, sand, pad animation and outline, and the background.
  In the web the background goes with the session: moved in stage 4. Full screen and Solo are never remembered.
- **Volume in dB**: the double-click of Vol. in the PAD card gives -1.4 dB to every pad of the card, as the web.
- **Region** acts on the selected pads and shows the last one clicked. The template has no playhead over the wave, the web draws one: the field shows it on the pad, and the template is not changed here.
- **The colour picker is JUCE's**, in a bubble over the panel, as SpinDrum.
- **Esc**: a drag (of the field or of a card), a control in use (nothing), the help, a menu that has the keyboard (only lets it go), full screen, the selection. One press, one of them.
- **Files dropped or loaded** now as in the web: on a pad, it and its selection; one file elsewhere, the selected pads and the next pad that is clicked; several, in order to the empty pads.
- **It starts as the web's**: eight still pads with Lines, together in the middle. It sounds at once, and nothing moves until somebody pulls a handle or presses Vectors (the owner was told).

## Stage 4 of the port: sessions, presets and the plugin's state (26 Dec 2026; branch `juce-port`)
Plan approved by the owner on 26 Dec 2026, with the four points marked (plan).
- **Files**: `ModelSessions.cpp` (all of it but the loading of files, that is in `Model.cpp`), `SessionsCard` in `ui/PanelCards.*`. From the templates, unchanged: `SessionRow.h`, `ReselectComboBox.h` (4a5d071) and `SessionStore.h` (2567af8). From SpinDrum
  53d59bd: how a missing sample waits (`pending`), the dialogs of the editor and the message after an import. The presets are the files of `presets/`, in the binary; they are the ones inside the web, checked.
- **The format is the web's** (schema 2), with three things more, that the web ignores: the `path` of each sample, `activeSample`, and `builtin:<name>` as the path of a sound that the app makes itself, so that a file of the user with the same name is not taken
  for it. The pads call their sample by its name, unique in the library, as in the web: each one opens the files of the other. Tested both ways: sessions of the web and of seven of its older versions, opened and saved by both, give the same.
- **A session file does not keep the shape of the field nor the size of the window** (plan), as in the web; the plugin's state does, because the shape is heard: the distances between circles change with it. With the editor open, the window stays as it is.
- **Opening a session adds its samples to the library**, and the ones that were there stay (plan), as SpinDrum. The plugin's state is the whole library: a sample that was deleted does not come back.
- **The background image** of a session is kept and saved again, not seen until stage 5 (plan). "new session" and "reset to default" remove it, as in the web.
- **The sessions that say "Circles" open** (plan: when the template let them): `olderNames`, asked for from here, is in the guide's `main` since 2567af8.
- **A missing sample** waits in its pad, with its region. It is looked for at its path, then next to the session file, then by its name in the library and among the sounds of the app. When it is loaded by hand, it links by itself.
  Three differences with the web, on purpose: there the region goes back to the whole sample when it links; a click on the square of a pad whose sample is missing gives it the last sample; and a preset does the same with that pad. Here the pad goes on waiting
  (guide, §5: each item keeps the sound it has), as in SpinDrum.
- **While the samples of a session load**, PAD says "loading: name". Another session opened meanwhile makes the first ones unwanted; what the user was loading goes to the library, not to the pads of the new session. A state asked for at that moment is whole.
- **Where the circles are**: only the engine knows, and it hears of things a moment later. It publishes how many orders it has taken; until it gets to the last one that placed a circle, the places are the model's. Before, a state asked just after opening a
  session had the circles of the session before. With no editor open, the processor reads them.
- **The state given by a host from another thread** stays pending until it has been applied, not until it begins to be: a host that asks for it in between got the old one. The pattern of the guide had that hole, in every app: told to its session, and corrected there; the code here is
  the guide's since 6ab1131 (it also refreshes the cache with nothing pending, as SpinDrum: the constructor asks for it).
- **The list of sessions goes into the state as XML that is already made**, and it is made again only when the list or the image change: with images of 600 KB in its sessions, the state took 20 ms (one) to 190 (nine), once a second in the message thread, and the
  field would have stopped each time. Now 0.3 to 2 ms.
- **Every pad comes again when a state is given**: its circle grows from nothing in 0.8 s, as when a session is opened in the web.
- **SESSIONS and SAMPLING are closed the first time** (guide §3), and "reset to default" does not open them. Closed, SESSIONS says which session is open.
- **The whole panel no longer fits in the window of the start**: SESSIONS takes 36 px more, closed. There is a scroll bar.
- **The mouse wheel never changes a value** (owner, 26 Dec 2026; common rule, guide §3): over a slider it scrolls the panel. `wheelOnlyScrolls` of `IxiUiKit.h` (6ab1131), at the end of the editor's constructor and in the colour picker, that is made later.

## Stage 5 of the port: the background image, SAMPLING and Rec WAV (26 Dec 2026; branch `juce-port`)
Plan approved by the owner on 26 Dec 2026.
- **Files**: from the templates (6ab1131), unchanged, `BackImage.h`. `SampleRecorder.*`, the meter of the SAMPLING card, its texts and Rec WAV (`ui/TopBar.*`, `PluginProcessor`) come from SpinDrum 53d59bd. `WavFile.h` is new: SpinDrum has the writing of the file twice,
  in the recorder and in the processor; here both use one. The tests are in `media_tests.cpp`.
- **The image**: PNG or JPG only (JUCE reads no WebP, the web does). A session of the web brings its picture inside, and it is shown and saved again as it came; one loaded here is a link to its file, as in the other JUCE apps. In the plugin's state the link goes with the
  sessions' list and Amount and Fit with the session, so that moving Amount does not make the list again. Over the image, the guides are white or black, whichever is seen better.
- **SAMPLING has the guide's five sources** (§6); the web has three. It starts with Clinamen output, as the web. The input is never sent to the output.
- **Gain of Clinamen output: +12.4 dB**, as SpinDrum. Checked with the guide's test: a pad's output sampled four times in a row into that pad moves its level by 0.12 dB in all.
- **An error of SpinDrum's recorder, corrected here**: stopped in the very block in which the sound gets to Start at, it went on "recording" without a file (the audio thread wrote its state over the one of Stop). With a test: 1663 of 4000 times before, none now. Told to the
  guide session (26 Dec 2026). Also: the audio thread empties by itself the 10 ms that are kept, and holding R does not start and stop again and again.
- **Names of the recordings**: rec-001.wav and on, after the highest number in the folder, in the library and among the missing samples: the library replaces a sample by another of the same name, and a missing one would link to the new file.
- **Where a recording goes** (as the web): to the pads that were selected at Stop, with Into selected; if not, to the next pad that is clicked.
- **Without an input**, the input sources do not start, and say why; Input + Clinamen output records only the output, and says it.
- **The settings of SAMPLING are the plugin's, not of the sessions** (they belong to the computer, not to the piece). "reset to default" leaves them as they are.
- **If Clinamen is closed while sampling**, the file stays in the folder, but it does not come to the library.
- **Rec WAV**: no dialog, `clinamen_YYYY_MM_DD_HH_MM_SS.wav`, 24-bit stereo, after the limiter and Master Volume; a mono output goes to both channels.
