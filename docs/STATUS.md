# Clinamen (Circles until 26 Dec 2026) — status (26 Dec 2026)

Read first: the guide (https://github.com/enrike/ixi-juce-guide), `CLAUDE.md`, `docs/DECISIONS.md` (the why of everything), then this.
The whole app is `web/index.html`. `README.md` and `docs/screenshot.png` show it to others: keep them up to date. The owner treats it as an experiment: big changes are expected, and parts may be thrown away.

Guide: 3d638a0 (the guide commit this app is up to date with).

## The port to JUCE (26 Dec 2026; go on from here)
Branch `juce-port`, from `main` (02e9913). The instructions are `docs/port-prompt.md`; the plan, what was decided and where each file comes from, the last section of `docs/DECISIONS.md`.

| Stage | State |
|---|---|
| 0 Plan | done, approved by the owner on 26 Dec 2026 |
| 1 Skeleton | done. Pushed on 26 Dec 2026 without building on GitHub (owner), only to go on in a new session |
| 2a Engine: motion, distance, grid, Sample, soft in and out, limiter | done, pushed on 26 Dec 2026. It gives the same samples as the web's in twelve scenes |
| 2b Lines, Spectral, Breath, Pluck and Klang, each in its file | done and pushed on 26 Dec 2026; the owner tried the Linux build ("todo ok"). The same samples as the web's in eleven more scenes |
| 2c The plate | done and pushed on 26 Dec 2026; the owner tried the Linux build ("todo ok"). The same samples as the web's in six more scenes |
| 3a The field: pads, circles, arrows, sand, mouse and menu | done and pushed on 26 Dec 2026; the owner tried the Linux build ("todo ok"). Drawn as the web's |
| 3b The panel, the top bar, the help and the cards that move and fold | done and pushed on 26 Dec 2026; the owner tried the Linux build of 5d3f785 ("todo bien"). The same as the web's |
| 4 Sessions, presets and the plugin's whole state | done and pushed on 26 Dec 2026; the owner tried the Linux build ("todo ok"). It opens the web's sessions, the old ones too, and the web opens its |
| 5 SAMPLING, Rec WAV, the background image | done and pushed on 26 Dec 2026, without building on GitHub (owner): **not tried by the owner yet** |
| 6 MIDI | **next**, medium effort: first decide with the owner what it does |
| 7 Final review | later (`docs/port-prompt.md`) |

- **Seen by hand in 3b** (the real Standalone, with a pretended mouse and keyboard on Linux): moving and folding cards, Esc, the help, full screen, F after a click on the panel.
- **Tests**: `clinamen_engine_tests <rate>`, `clinamen_plugin_tests`, `clinamen_host_tests` (VST3 and LV2), pluginval 5 (VST3): all pass on Linux. ASan + UBSan: the three of them. TSan: the engine with two threads, and the plugin tests, without reports.
  Not tried: Windows, macOS, a real sound card, a DAW.
- **The reference**: `node plugin/tests/web/make-reference.js` runs the web's engine and saves its output (`plugin/tests/web/README.md`); `reference_tests.cpp` does the same with the C++ one and compares. Only to be run when a scene is added.
- **What it opens with**: the web's eight still pads with Lines. The field and the panel are whole, with mouse, menu and keys (H, V, F11, Space, F, G, C, R, Del, Esc).
- **CPU** of the engine alone, in this container, 32 pads of the six sources with the plate: 16 to 30 % of a core at 48 kHz, 30 to 40 % at 96. The rest, and the peaks of small blocks, in DECISIONS.
- **Build**: `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release [-DJUCE_DIR=<JUCE 9.0.6>]`, `cmake --build build`, `scripts/run-gui-tests.sh ctest --test-dir build`. A new container needs the apt packages of `.github/workflows/build.yml`.
- **Seen by hand in 4** (the real Standalone on Linux): a preset from the menu, Save with its dialog, closed and opened again: everything comes back.
- **Sessions**: `ModelSessions.cpp`, and the last section of DECISIONS. `node plugin/tests/web/make-sessions.js` makes the sessions of the web that the tests open, and also opens in the web the ones that `clinamen_plugin_tests <folder>` saves.
- **Seen by hand in 5** (the real Standalone on Linux, without a sound card: a null device that goes much faster than real time): R starts, the minute ends it, the file is in Music/Clinamen/recordings and in the library.
- **Stage 5**: `SampleRecorder.*`, `WavFile.h`, `SamplingCard` and the image row in `ui/PanelCards.*`, Rec WAV in `ui/TopBar.*` and `PluginProcessor`; the why, in the last section of DECISIONS. `media_tests.cpp` tests all of it.
- **For 6**, what there is:
  - Nothing of MIDI is written nor decided: what notes and controllers do is the owner's to say (`docs/port-prompt.md`). See first what the guide and the other apps do.
  - `CMakeLists.txt` and `acceptsMidi` say if the plugin takes MIDI; a host remembers it, so it is better before the first release.
  - The engine takes orders through `EngineControl`, from the message thread. MIDI comes in the audio thread: it needs its own way in, without locks.
- **Still not decided** (ask first): the plugin's code (`Clnm`, provisional), a global Detune, changes in "reset to default", chords in Note.

## The web prototype, closed (26 Dec 2026)
**`web/` is closed** (owner, 26 Dec 2026), at 213b879: next is the port, in a new session that starts from `docs/port-prompt.md`.
**`card-order`** (it contains `pad-look`) was merged into `main` on 26 Dec 2026, when the owner said so. What it brought:
- **`pad-look`: a designer's icons in the pads.** Approved by the owner (26 Dec 2026); README, screenshots and the test `kq` are up to date with them. Selection stays the blue frame (decided). Pad outline is an option in SETTINGS, Off (decided). The pulse of Sample was made stronger: approved by the owner (26 Dec 2026).
- **`card-order`: the cards of the panel can be moved**, by a small bar at the top, **and every card folds**; closed, they still tell what matters. Both confirmed by the owner (26 Dec 2026).
- Scramble has a fourth button, **Vectors** (asked by the owner; approved on 26 Dec 2026), in the same branch. Phones looked at: see DECISIONS.
- **The name is Clinamen** (owner, 26 Dec 2026), in the same branch; who else uses it, in DECISIONS. The owner renamed the repository too, the same day: `enrike/Clinamen` (GitHub redirects the old address; never make another repository called Circles).
- The owner tried moving the cards and asked for the bar, the folding and the double-click. **Proposed to the guide session** (26 Dec 2026, owner's yes): cards that move and all fold. Answer: noted in the guide as an idea, its rule does not change for now; suggested there: Circles first, in its JUCE port, then the shared part goes to `templates/`.
- Also sent to it, as an idea to think about (owner's yes): the common C++ linked, not copied. The owner then asked to evaluate it: see "Common code" below. The guide session noted the idea too: not before Circles is in JUCE and the other apps are up to date.
- In line with the guide at 9ef1b94 (26 Dec 2026): **Esc never stops the sound** (its row 21) and **Panel and Full Screen as icons** (row 22) and **copy sound / copy all, stop / play in the menu** (row 24), in the same branch; merged and told to the guide session. Closing `web/` added two small rules of the guide: the bar keeps its buttons in narrow windows, and Esc does nothing with a control of the panel held.

## Common code of the apps: copied or linked? (evaluated 26 Dec 2026; not decided, and the guide session's to do)
- On GitHub that day, `main` of each app against the guide at f60a586: Slicer, SpinDrum and SHELL are behind only in `RegionEditor.h` (one day old). GrainBox has 7 old files and StockSynth 5 (fewer in their work branches), Lauki 2.
  Changed by hand: `PitchGrid.h` in Lauki and StockSynth (another namespace), `TimedMessageLock.h` in Lauki (one include), and `StandaloneApp.cpp` in all, as meant.
- The common .h / .cpp changed in 23 commits since 5 Dec, 13 of them on 24 and 25 Dec: they are not stable yet.
- Better than a submodule: CMake's `FetchContent` with a pinned commit, which all six apps already use for JUCE. Nothing changes in how they are cloned nor in CI.
- Tried in a throwaway copy of SpinDrum: 23 files changed, its 13 copies gone. The standalone builds on Linux and its engine and plugin tests pass; Windows, macOS and the host tests not tried.
- Advice: suitable, but later: when Circles is in JUCE, Lauki, GrainBox and StockSynth are up to date, and the common files have gone some weeks with few changes. Try it first in one app.

## Branches
- `card-order` and `pad-look`: merged on 26 Dec 2026; `pad-look` can be deleted. The next changes of `web/` start from `main`, on a new branch.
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
  PAD CONTROL, MOTION, PLATE, SAMPLING, SESSIONS, SETTINGS; all fold, and can be moved.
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
1. To hear the port, when there is a build to download (the next "sube"): Play and Stop, the eight pads that move, with the six sources, whether anything clicks. 2. Whether the app opens playing (as the others, as it is now) or stopped (as the web). 3. The last sample of a loop (DECISIONS, last section).
4. Before the first public version: a trademark check of the name, and the code of the plugin.

## Next: the port to C++/JUCE (plan of the owner, through the guide session, 25 Dec 2026)
- The questions by ear are closed (25 Dec 2026).
- **`web/` is frozen as the reference at 213b879** (26 Dec 2026): the port is compared with it. A change to it from now on is told to the owner first, and its commit written here.
- A **new session** does the port, on a branch, and `web/` stays: guide §12 and `templates/` first, then DECISIONS ("Port notes").
  Order: skeleton from the templates; engine, compared by measurements with the web's (same state, same output within a tolerance);
  interface with the common parts; sessions and the four presets; background image; MIDI last. Small builds that can be tried soon.
- `docs/port-prompt.md` has the stages with the effort each one needs, what to take from the other apps (SpinDrum as the base, the common files from `templates/`) and the errors not to bring along. One stage per session. Code of SonicPen (a private repository) may be copied here: owner, 26 Dec 2026.
- The name is Clinamen. Keep it and the codes of the plugin in one place: they cannot change after the first release. The codes are not decided: ask the owner.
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
- MIDI.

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
