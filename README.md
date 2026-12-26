# Clinamen

**Clinamen** is a spatial instrument by [ixi audio](https://www.ixi-audio.net): pads on a 2D field, each with a sound and a circle that travels on
its own. Where a circle is sets the pitch and the pan of its pad, and how close it comes to another circle sets the volume, so the circles do the
mixing as they meet and part. It plays by itself and is meant to be played live.

![Clinamen: the field with the pads, their circles and the sand of the plate on the left; the panel on the right, with the pad, its sound source, the motion and the plate](docs/screenshot.png)

The clinamen is the small swerve that, for Lucretius, makes the atoms meet. The app is a new version of Circles, a Python / Mirra app by ixi software, with the user interface of the other ixi audio apps
([Lauki](https://github.com/enrike/Lauki), [Slicer](https://github.com/enrike/slicer), [SpinDrum](https://github.com/enrike/spindrum)).

> **This is a prototype**, one web page that runs in the browser. It is being turned into a native app in C++ / [JUCE](https://juce.com), like the other ixi audio
> apps: standalone and as a VST3, LV2 and AU plugin, for Windows, macOS and Linux (`plugin/`: it has the sound, the field, the panel, the sessions and the presets; recording, the background image and MIDI are missing). Until then it can still change a lot.

## Try it

Download [`web/index.html`](web/index.html) (the *Download raw file* button) and open it in a browser. Press **Play**, pull the handle of a pad and
listen. Nothing else is needed, not even a connection. It is tested in Chromium; Firefox and Safari have not been tried yet.

## How it works

- **Circles.** Left / right is the stereo pan, bottom / top the pitch (within the Pitch Range, −12…+12 semitones by default). A circle grows when
  another one comes within *Reach*, and its size is the volume of its pad: with no other circle near, it is silent.
- **Handles.** The arrow on a stalk around each square sends its circle travelling: its direction, and the farther it is pulled, the faster. A circle can
  also be taken by its centre and moved by hand, even while it travels, and thrown.
- **The plate.** The field is a plate that resonates. The sound of a pad goes in where its square is and comes out where its circle is, and every place
  answers in its own way, so the timbre changes when a square is moved and as the circles travel. The sand on the field gathers where the plate stands still.
- **Six sound sources**, one per pad: *Sample* (a region of an audio file, looping), *Lines* (an oscillator that glides), *Spectral* (a cloud of
  frequencies), *Breath* (the same, of noise), *Pluck* (a string) and *Klang* (a bell or a piece of metal). Pluck and Klang are struck when the circles meet.
- **A pad looks as it sounds.** Its shape follows its source and changes with its controls: the wave of a Sample, an irregular pentagon that turns with the Partials of Klang, a
  rhombus that gets sharper with the Brightness of Pluck... Around it, a pulse shows how loud it is.
- **Rhythm and chaos.** Pluck and Klang can repeat at a tempo of their own, in BPM, and *Sync* makes the pads that have it on count together. *Detune*
  moves the pitch of any pad at random, up to a semitone, also away from the notes of a scale.
- **One pad, several or all.** The cards of the panel act on the selected pads, or on all of them when none is selected; their label says which.
  *Solo* lets you hear only the selected pads while the other circles go on.
- **Pitch Grid.** Off, Cents, Scale or Harmonic, as in Slicer and Lauki: what the pitch of every circle is rounded to as it moves.
- **Background image.** Put a picture of yours behind the field and play over it: a score, a graphic score, a map, a photo... Load it in SETTINGS or drop it on
  the window; *Amount* mixes it with the background colour. It is only to be seen: it does not change the sound.
- **Scramble** sends the squares, the circles or both to random places, and *Vectors* gives the circles random directions and speeds. Up to 32 pads.
- **Sampling** records an audio input, the output of Clinamen or both into a new sample (up to 1 minute). **Rec WAV** records what you hear.
- **Sessions** store every pad, the settings, the background image and the names of the samples as JSON files.
- **Presets.** Four sessions to start from: Calm, Rhythm, Melody and Extreme. They keep your samples and your background image.
- **Full screen** (V) leaves only the field.

![Clinamen with a graphic score as the background image: the circles travel over its staves, curves and blots](docs/background.png)

Press **Help** in the app for the full description of every control and the shortcuts.

## Contents

| File | Contents |
|------|----------|
| `plugin/` | The JUCE version, in progress. To build it: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, then `cmake --build build` |
| `web/index.html` | The whole prototype. The audio engine is an AudioWorklet with no page code and with fixed pools, so that it can be ported to C++ as it is |
| `presets/` | The four presets as files, the same that are inside the page |
| `docs/STATUS.md` | Where things stand and what is pending (read first) |
| `docs/DECISIONS.md` | Why everything is as it is |

The rules shared by all the ixi audio apps are in [ixi-juce-guide](https://github.com/enrike/ixi-juce-guide).

## Credits and license

The synthesis comes from SonicPen, and Klang from [FishTank](https://github.com/enrike/FishTank), both by ixi audio.

Copyright (C) 2026 ixi audio (www.ixi-audio.net)

Clinamen is free software: you can redistribute it and/or modify it under the terms of the **GNU General Public License** as published by the Free
Software Foundation, either **version 3** of the License, or (at your option) any later version. It is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
See [`LICENSE`](LICENSE).
