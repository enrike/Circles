// Clinamen — quick help. SPDX-License-Identifier: GPL-3.0-or-later
#include "HelpOverlay.h"

namespace clinamen
{
using namespace juce;
using namespace ixi::ui;

// in pieces: a compiler may not take a longer one
const char* const HELP_TEXT =
R"(THE IDEA

Every square is a pad that holds a sound: synthesis, as in SonicPen, or a looping sample, as in Lauki. Each pad has a circle that travels on its own, as in the original Circles. The circle says what sounds:
- left ↔ right = stereo pan (−1 to +1); bottom ↔ top = pitch (the Pitch Range, ±12 semitones by default);
- it grows when another circle comes within Reach, and its size is the pad's volume: with no other circle near, there is no sound. The circles do the mixing.
The square says where the sound goes into the plate: the field is a plate that resonates, and every place answers in its own way. The circle listens to it from where it is (see PLATE). The handle, the arrow on a stalk around the square, sends its circle travelling.

GET STARTED
- It opens playing: the pads start with synthesised sounds, together in the middle, and their circles still. Stop and Play are in the top bar.
- Drag a handle to set its circle moving: its direction is where the circle goes, and the farther the arrow from the square, the faster. On the square's edge the circle stays still, and the dot is grey, with a bar and no stalk; a grey broken stalk means that Freeze or Speed 0 holds it. Sideways it moves across the stereo field; up or down it changes pitch.
- Take a circle by its centre (the small icon) and drag it, also while it travels: pitch, pan and volume follow your hand. Let it go while your hand moves and you throw it.
- Drag a square around the field and hear the plate change. It is easiest to notice with a high Amount in PLATE.
- Choose another sound for the pad in SOUND SOURCE.

PADS
- Click a pad to select it; Shift/Ctrl/Cmd+click adds or removes; drag on empty space to box-select. Changes in the PAD and SOUND SOURCE cards apply to every selected pad; selected pads move together.
- Vol. −60 to +6 dB, then scaled by its circle. Mute silences the pad while its circle goes on. Lock: neither the square nor its circle can be moved by hand (the circle still travels).
- Solo: only the selected pads are heard; select another and you hear that one. The other circles go on moving and still set its volume, so it sounds as it does among the rest: to find out what each pad does, or where its square sounds best. With none selected, all are heard. Loading a session turns it off.
- The PAD card changes the selected pads; with none selected, all of them: as in SOUND SOURCE, its label lights up in amber: ALL PADS. With more than one pad, Vol. shows the loudest and moves them all together, keeping the differences (double-click: all to −1.4 dB), and a switch with neither side lit means that some are on and some off.
- The icon on the square and in the centre of its circle is its sound source (on the square, a Sample shows its own wave); the colour tells which circle belongs to which square. The PAD card shows the colour of the selected pad, or of the two or three selected. Beside the pad are its number and, if it is locked, a padlock; a muted pad is pale and crossed out. A selected pad has a blue frame around it and a blue ring around the centre of its circle.
- The shape of a pad tells its sound. Sample: a square with the wave of its region in four bars (an arrow beside it: Reverse). Lines: a round shape with a sine, deeper and more uneven with Tone. Spectral: a barrel with three rows, more unequal with Shimmer. Breath: lobes and grains, deeper and more scattered with Shimmer. Pluck: a rhombus, sharper with Brightness. Klang: an irregular pentagon, a different one for each pad; Partials turns it. The other controls do not change the shape. In Pluck and Klang a dot goes round the pad while it is being struck, once per blow of Repeat, and is at the top when it strikes: pads with Sync and the same BPM turn together.
- A sounding pad has pulses, bigger and stronger the louder it is: waves (Lines, faster the higher), rows (Spectral), grains (Breath), a ring at every pluck (Pluck), two at every blow (Klang), or bars that follow the level of its Sample, whose playhead crosses the square once per loop, also while the pad is silent, and from right to left with Reverse. With Pad animation off, a still ring of its colour tells that it sounds.
- Right-click a pad for its menu: mute, copy all to another pad, lock, clone, delete, stop or play, freeze the circles; with a Sample, also reverse, import, choose or copy the sound. On a selected pad it acts on the whole selection.
- Copy a pad: drag from one pad to another with the right button (Ctrl+drag on a Mac). It copies the sound: the sample, its region, Reverse and Loop crossfade; with Shift, all: also the volume, every setting and the direction and speed of the circle. A pad of synthesis always copies all. A label by the pointer says which. The other pad keeps its place, Mute and Lock. On a selected pad, every selected pad gets it. Esc cancels.
- PAD CONTROL: New Pad (its circle grows little by little, so it comes in softly) and Clone (the selected pads) make pads, up to 32. Reset Positions, Kill and Scramble act on the pads its label says: PAD #1, 3 PADS or, with none selected, ALL PADS. To remove all of them, Kill asks “Sure?” first; Del only removes selected pads. To stop the sound: Stop, above.
- Scramble sends the selected pads (or all) to random places of the whole field: Pads moves the squares (the answer of the plate), Circles the circles (pitch, pan and volume), Both the two, each to its own place. Locked pads stay. Vectors gives every circle a random direction and speed, and moves nothing else.

SOUND SOURCE
- What a pad sounds like: a Sample, or one of five synthesis sources (four from SonicPen, Klang from FishTank). The card shows the controls of the source chosen. It changes the selected pads; with none selected (click on the empty field), it changes all of them (only Region needs a selected pad): its label lights up in amber: ALL PADS.
)"
R"(- Sample: choose one in the menu, or Load Sample(s) to add your own; delete takes the one shown out of the library, delete all empties it. Region is the part that loops, of the selected pad (with none selected it says so: each pad has its own): drag its handles or the band; a click outside the band brings the nearest edge there; Full or a double-click resets it. Reverse plays it backwards. Loop crossfade smooths the point where it repeats (5 ms).
- You can also drop audio files on the window. On a pad, the first file goes to that pad (or to the selection it is part of), whatever its source, and the pad changes to Sample. Otherwise one file goes to the selected pad(s) and to the next pad you click; several files go, in order, to the pads that have no sample.
- A Sample pad that is empty (dashed) takes the last sample you chose when you click it.
- Note (the synthesis sources): what the pad plays at 0 st; the height of its circle goes up and down from there.
- Lines: one oscillator. Tone goes from pure to reedy; Glide sets how slowly it follows its circle (with a Grid, how it slides from note to note).
- Spectral: a cloud of up to 16 frequency bands around the circle's pitch: continuous, the notes of the Scale chosen in SETTINGS, or the harmonic series of the lowest pitch of the range. Shimmer makes them breathe. Breath: the same, but every band is noise.
- Pluck: a string, plucked while its circle meets another one, harder the closer they are. Repeat: in BPM, or once per meeting, when they are closest. Ring time and Brightness shape the string, which rings on when the circles part: a thin ring round its circle shows it, smaller and smaller until it is silent.
- Klang: a bell or a piece of metal, struck once every time its circle meets another one (or again and again, with Repeat in BPM), harder and brighter the closer they are. Partials: how rich it is; Harmonic: from a bell to a string; Ring time; Attack: from a hard blow to a slow swell. It follows the height of its circle while it rings, and a thin ring shows how much of it is left, as in Pluck. With still circles and Repeat on “once”, it sounds only one time: pull the handles, or bring the circles together by hand.
- Detune (every source): makes the pitch dance at random around its place, up to ±100 cents (a semitone). Pluck and Klang take another pitch at every blow, Sample at every loop; Lines, Spectral and Breath drift. It comes after the Grid, so the notes of a scale leave their place too. Around ±10 it is a slight life in the sound; over ±40, clearly out of tune. Off all the way left.
- Sync (Pluck and Klang, with Repeat in BPM): the pads that have it on count from the same moment, that of Play, each at its own BPM. Two pads at 120 strike together; 120 and 180 make two against three. A pad comes in on its next beat, even if its circle has been away. Off, each pad starts to count when its circle meets another.

MOTION
- Drag a square's handle around it to aim its circle; pull it out for speed, push it to the square's edge to stop it. Its arrow shows where the circle goes now: when the circle bounces, the arrow turns and the stalk stays.
- By hand: drag a circle by its centre. While you hold it, it waits for you. Let it go while your hand moves and you throw it: it goes on that way, the faster your hand the faster (up to the longest handle), and the handle of its square turns to show it. Stop your hand first, and it goes on with the direction and speed it had. The circles of the selected pads move together, and are thrown together. If a square or a handle covers it (as when the pads have just started), hold C while you take it.
- Speed of every circle; Reach: how close two circles must be to grow (the original: 200, with the field 600 high). Low, the circles meet now and then, with silences between; over about 300, nearly all of them sound all the time. A circle with no other one near is silent.
- Circles leave on one side and come back on the other, or bounce on the edges (Space). F freezes them.

PLATE
- Every pad sounds through a plate, like a sheet of metal. Its sound goes in where the square is, which wakes some resonances and leaves others still, and comes out where the circle is, as if a microphone travelled over the plate. So the timbre changes when you move the square, and by itself as the circle travels. Neither changes the volume: that is only how close the circle is to another one, at any height.
- Amount: from off (the dry sound) to 100% (only the plate). Size: from a small, high plate to a large, low one; in between, the two sound together. Ring: how long it goes on ringing, also after a pad falls silent. Stop silences it. Damp: what it is made of: the high resonances ring longer and louder, like metal (left), or die at once, like wood (right). It is easiest to hear with Pluck and Klang.
- The faint sand on the field gathers where the plate stands still at that moment, so it moves with what sounds. Its colour does not change: it tells what a square wakes at that place, from mostly low resonances (red) to higher ones (violet). Sand off hides it; the sound stays the same.

SAMPLING
- Records a sound into the library. Source: an input of the sound card (Input 1, Input 2, or the two), Clinamen output, or both together. The input is never heard through Clinamen. In a DAW, it has to give Clinamen an input.
- Gain: the level of the recording, one setting per source. Clinamen output starts at +12.4 dB, so that a pad plays the recording about as loud as what you sampled.
- Start at (off all the way left) waits until the source reaches that level, and keeps the 10 ms before it. Sample (R) starts and stops; a recording stops by itself after 1 minute. They are saved as rec-001.wav, rec-002.wav… in Music/Clinamen/recordings.
- Into selected off: the recording goes to the next pad you click. On: straight to the selected pads.
- Its card may be closed: its line still shows the level and the state (READY, WAITING or the time), and R works the same.

SESSIONS, SETTINGS, TOP BAR
- A click on the title of a card, or a double-click on its bar, opens or closes it; closed, it still tells what matters (SESSIONS, the name of the session that is open). Drag a card by the small bar at its top to move it (Esc cancels): the app remembers the order.
- Save, in SESSIONS, writes the settings, every pad and its sample (its name and where its file is) to a JSON file. Import opens one or several, also the ones of the web version; you can drop them on the window too. A sample that is not where it was is looked for in the folder of the session. If it is not there either, the pad says that it is missing: load a file with that name and it links by itself, with its Region.
- Presets: the Session menu comes with four, 1 Calm, 2 Rhythm, 3 Melody and 4 Extreme, to start from. They bring their pads and settings, and leave your samples and your background image as they are. Pick one again to go back to it; Save writes your version to a new file. × takes one off the list for good.
- In a DAW, the project keeps everything: the pads and where their circles are, the samples, the settings, the background image and the list of sessions.
- reset to default, in SETTINGS, brings back the settings, the layout of the pads and the cards of the panel, and removes the background image. The sounds of the pads and the samples stay.
)"
R"(- Pitch Range and Grid (Off / Cents / Scale / Harmonic, as in Lauki): the notes a circle takes as it moves; Off = it glides. In Scale and Harmonic the solid lines are the notes and the dashed ones the other semitones: a circle takes each note when it touches its line, with a ring, and keeps it until it touches another. Scale has sixteen scales; the notes of Pelog are those of the gamelan, between our semitones. Background (its colour), Guides (G) and Pad animation (pulses, playhead and the ring of a circle that changes note; off saves CPU). Pad outline: a thin dark line around the pads.
- Image, in SETTINGS: a picture of yours behind the field: a score, a graphic score, a map or a photo to play over. PNG or JPG, from the button or dropped on the window. Amount mixes it with the background colour. Stretch fits it to the field, so every pad stays on the same point of the image whatever the window; Crop keeps its proportions. × removes it. It changes nothing in the sound. The sessions keep where its file is, not a copy (the ones of the web version bring theirs inside).
- When a lot sounds at once, a limiter lowers the volume for a moment, so that it does not distort. If it is too much, lower Vol.
- Meters in dBFS with peak hold (click on the numbers to reset them). Rec WAV records what you hear to a 24-bit stereo WAV in Music/Clinamen, until you click it again. The ixi logo opens www.ixi-audio.net.
- Messages come up at the bottom right of the field. A red one says that something could not be done or found.
- The panel button, in the top bar, hides or shows the panel. The full screen button (V or F11) leaves only the field; the mouse, the right-click menu and the keys go on working. Esc comes back, as does the button that shows when the pointer is near the top.
- Esc never stops the sound. Each press does one thing, the first that applies: cancels a drag, closes the menu or this help, leaves full screen, or clears the selection.

SHORTCUTS
Space ................. Edges: wrap / bounce
F ..................... Freeze
C + drag .............. Take a circle that is under a square
G ..................... Guides
R ..................... Start / stop sampling
Del ................... Kill the selected pads
V / F11 ............... Full screen: only the field
Esc ................... Cancel a drag / close / leave full screen / select none
H / ? ................. This help
Right-click ........... Menu of a pad
Right-drag ............ Copy a sound (with Shift, all of the pad)

Clinamen, by ixi audio, www.ixi-audio.net: free software under the GNU GPL v3 or later. Based on Circles, a Python / Mirra app by ixi software, and on Lauki; synthesis from SonicPen.)";

HelpOverlay::HelpOverlay()
{
    body.setMultiLine (true, true);
    body.setReadOnly (true);
    body.setScrollbarsShown (true);
    body.setCaretVisible (false);
    body.setFont (sans (12.5f));
    body.setColour (TextEditor::backgroundColourId, Colours::white);
    body.setColour (TextEditor::outlineColourId, Colours::transparentBlack);
    body.setColour (TextEditor::focusedOutlineColourId, Colours::transparentBlack);
    body.setColour (TextEditor::textColourId, slate700);
    body.setText (String::fromUTF8 (HELP_TEXT), false);
    body.setWantsKeyboardFocus (false);
    addAndMakeVisible (body);
    closeBtn.onClick = [this] { setVisible (false); };
    addAndMakeVisible (closeBtn);
}

void HelpOverlay::paint (Graphics& g)
{
    g.fillAll (slate900.withAlpha (0.45f));
    g.setColour (Colours::white); g.fillRoundedRectangle (panelArea.toFloat(), 8.0f);
    g.setColour (slate800); g.drawRoundedRectangle (panelArea.toFloat().reduced (0.5f), 8.0f, 1.0f);
    g.setColour (slate900); g.setFont (sans (15.0f, true));
    g.drawText ("Clinamen", panelArea.getX() + 16, panelArea.getY() + 10, 90, 22, Justification::centredLeft);
    g.setColour (muted); g.setFont (sans (11.0f));
    g.drawText ("quick help", panelArea.getX() + 104, panelArea.getY() + 10, 100, 22, Justification::centredLeft);
    g.setFont (mono (9.0f));
    g.drawText ("Esc to close", panelArea.getRight() - 116, panelArea.getY() + 10, 100, 22, Justification::centredRight);
    g.setColour (slate200);
    g.fillRect (panelArea.getX(), panelArea.getY() + 40, panelArea.getWidth(), 1);
    g.fillRect (panelArea.getX(), panelArea.getBottom() - 48, panelArea.getWidth(), 1);
}

void HelpOverlay::resized()
{
    panelArea = getLocalBounds().reduced (16).withSizeKeepingCentre (std::min (680, getWidth() - 32), std::min (760, (int) (getHeight() * 0.88)));
    body.setBounds (panelArea.getX() + 12, panelArea.getY() + 44, panelArea.getWidth() - 24, panelArea.getHeight() - 96);
    closeBtn.setBounds (panelArea.getRight() - 16 - 70, panelArea.getBottom() - 38, 70, 28);
}

} // namespace clinamen
