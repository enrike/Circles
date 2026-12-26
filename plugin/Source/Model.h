// Clinamen — model (message thread): the pads, the sounds and the selection, with or without an editor, and the way to the engine.
// It lives in the AudioProcessor. Sessions and the plugin's state come in stage 4. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>

#include "dsp/BuiltInSounds.h"
#include "dsp/EngineControl.h"

namespace clinamen
{

constexpr float MASTER_MIN_DB = -60.0f;                       // and below: silence
constexpr float MASTER_DEFAULT_DB = -1.9382003f;              // the web's 0.8
constexpr float DEFAULT_PAD_DB = -1.4f;
constexpr double HANDLE_R0 = 20.0, HANDLE_MAX = 80.0;         // units: the handle's ring (speed 0) and its longest reach past it
constexpr int MAX_SAMPLE_MINUTES = 30;                        // longer files are refused, as in Slicer (a damaged header can claim hours)

constexpr Plate::Settings DEFAULT_PLATE { 0.5, 0.5, 0.5, 0.5 };       // Amount, Size, Ring, Damp: the web's app. Its card comes in stage 3b

inline juce::String formatDb (float db)
{
    return db <= MASTER_MIN_DB ? juce::String::fromUTF8 ("-\xe2\x88\x9e dB") : (db > 0 ? "+" : "") + juce::String (db, 1) + " dB";
}
juce::String formatPitch (double st, bool cents);             // cents: two decimals when it is not a whole tenth
juce::String formatPan (double pan);
juce::String noteName (int midi);
juce::String sourceName (Source);

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

/** The settings of the sources that are not Sample; each one uses some. The web's defaults. */
struct Synth
{
    double note = 57, tone = 0.15, glide = 0.35;
    int bands = 0;
    double shimmer = 0.2, ringTime = 0.55, bright = 0.55, rate = 2;
    double partials = 8, harmonic = 0, decay = 0.5, attack = 0, blows = 0;
    bool sync = false;
    double detune = 0;                                        // cents, of every source
};

/** A pad as the interface has it. Where its circle is, and what it does, comes from the engine. */
struct PadItem
{
    int id = 0;                                               // 1, 2, 3...: never used twice; its colour
    int slot = -1;                                            // in the engine
    double hx = 0.5, hy = 0.5;                                // its square, 0..1 from the top left
    double ha = 0, hm = 0;                                    // the handle: the direction of its circle (radians) and its speed (units)
    Source src = Source::Sample;
    Synth synth;
    int sampleId = 0;                                         // 0 = none
    double t0 = 0, t1 = 1;
    bool reverse = false, loopXfade = false, muted = false, locked = false;
    float volDb = DEFAULT_PAD_DB;
    bool selected = false;
    uint32_t given = 0;                                       // +1 when it gets a sound: it flashes

    // from the engine
    double x = 0.5, y = 0.5;                                  // its circle
    double sx = 1, sy = 1;                                    // +-1: turned round by a bounce
    double d = 0;                                             // the diameter of its circle, units
    float level = 0, phase = 0;
    std::optional<double> line;                               // its note on the grid, semitones
    uint32_t starts = 0;

    bool hasSound() const { return src != Source::Sample || sampleId != 0; }
    bool isStruck() const { return src >= Source::Pluck; }    // they sound by blows
};

struct SampleItem
{
    int id = 0;
    juce::String name, path;                                  // path: empty when the app made it
    double seconds = 0;
    std::vector<float> peaks;
};

class Model
{
public:
    explicit Model (Engine&);
    ~Model();

    struct Listener
    {
        virtual ~Listener() = default;
        virtual void padsChanged() {}                         // added, removed, moved, any value, selected
        virtual void settingsChanged() {}
        virtual void libraryChanged() {}
        virtual void toast (const juce::String&, bool /*isError*/) {}
    };
    void addListener (Listener* l) { listeners.add (l); }
    void removeListener (Listener* l) { listeners.remove (l); }
    /** isError: something could not be done or found (red and longer, guide §3). */
    void notifyToast (const juce::String& s, bool isError = false) { listeners.call ([&] (Listener& l) { l.toast (s, isError); }); }

    // ---- what the audio thread reads ----
    /** The app opens playing, as the others: a plugin that opened stopped would be silent in its song. */
    std::atomic<bool> playing { true };
    /** The shape of the field, which gives the distances. The last one stays with the editor closed, as in the web. */
    std::atomic<double> aspect { 4.0 / 3.0 };
    /** The ruler's tick, 10 cents or 50 in a low field: what Cents rounds to. */
    std::atomic<double> centsStep { 10.0 };
    std::atomic<bool> freeze { false }, bounce { false };
    /** All but the master volume. From any thread. */
    EngineParams engineParams() const noexcept;

    bool isPlaying() const { return playing.load(); }
    void togglePlay();
    void setFreeze (bool);
    void setBounce (bool);

    // ---- of the interface only ----
    juce::Colour background = juce::Colours::white;
    bool guides = true, padAnimation = true, padOutline = false, sand = true;
    void setGuides (bool);
    bool isFieldDark() const { return background.getPerceivedBrightness() < 0.5f; }

    // ---- pads ----
    std::vector<PadItem> pads;                                // in the order of their numbers; the last one is drawn on top
    int primaryId = -1;                                       // the one that the panel shows (last clicked)
    PadItem* getPad (int id);
    const PadItem* getPad (int id) const;
    int padNumber (int id) const;                             // 1, 2, 3...
    std::vector<int> selectedIds() const;
    /** Its place, handle, sound and settings, from `like`. 0 when there is no room. */
    int createPad (PadItem like);
    void removePads (const std::vector<int>& ids);
    /** Copies beside the squares, dx to the right (0..1), selected. */
    void clonePads (const std::vector<int>& ids, double dx);
    /** Changes some pads, and tells the engine what is not the same. Not for their circles. */
    void editPads (const std::vector<int>& ids, const std::function<void (PadItem&)>&);

    void select (const std::function<bool (const PadItem&)>& which);
    void selectOnly (int id)      { select ([id] (const PadItem& p) { return p.id == id; }); primaryId = id; }
    void toggleSelected (int id);

    /** Carried by hand, 0..1: it goes there and waits. Then let go. */
    void holdCircle (int id, double x, double y);
    void dropCircle (int id);

    /** The pads that get a sound given to that one: the whole selection when it is part of it (guide §3). */
    std::vector<int> soundTargets (int id) const;
    /** The sound (sample, region, Reverse and Loop crossfade) or all of it (every setting, and the direction and speed of its circle; always from
        a pad without a sample). The others keep their place, that of their circle, number, Mute, Lock and selection. */
    void copyPad (int from, const std::vector<int>& to, bool all);
    /** They play that sample from now on. */
    void setPadSample (const std::vector<int>& ids, int sampleId);
    bool hasSample (const PadItem& p) const { return p.src == Source::Sample && getSample (p.sampleId) != nullptr; }
    juce::String soundName (const PadItem&) const;
    juce::String padsText (const std::vector<int>& ids) const;      // "pad 3", "4 pads"

    double pitchOf (const PadItem&) const;                    // semitones, by the height of its circle and the grid
    double panOf (const PadItem& p) const { return juce::jlimit (-1.0, 1.0, p.x * 2 - 1); }
    juce::String describe (const PadItem&) const;             // its note, pitch and pan now

    // ---- library ----
    std::vector<std::unique_ptr<SampleItem>> library;
    const SampleItem* getSample (int id) const;
    int lastSampleId = 0;                                     // for the next empty pad that is clicked
    /** Reads audio files in the background; the first one goes to those pads. */
    void importAudioFiles (const juce::Array<juce::File>&, std::vector<int> toPads);
    bool isLoading() const { return loading > 0; }
    static bool isAudioFile (const juce::File&);

    // ---- the engine ----
    EngineControl control;                                    // the pads and the samples go to the engine through it
    const Status& status;
    /** Brings what the engine says to the pads; for the editor's timer. True when something has changed. */
    bool readEngine();

    juce::ValueTree toValueTree() const { return juce::ValueTree ("MODEL"); }   // pads and settings: stage 4
    void fromValueTree (const juce::ValueTree&) {}

private:
    struct Loaded { juce::String name, path; SampleData data; std::vector<float> peaks; };
    struct Problems { juce::StringArray tooLong, noMemory, unread; };
    void onFilesLoaded (std::vector<Loaded>, const Problems&, const std::vector<int>& toPads);
    int addToLibrary (Loaded);
    void startScene();
    void measureDistances();
    void notifyPads()     { listeners.call ([] (Listener& l) { l.padsChanged(); }); }
    void notifySettings() { listeners.call ([] (Listener& l) { l.settingsChanged(); }); }

    juce::ListenerList<Listener> listeners;
    int nextPadId = 1;
    uint32_t seenBlocks = 0;
    double seenAt = -1e9;                                     // ms: when the engine last worked
    bool engineRuns = false;
    int loading = 0;
    juce::AudioFormatManager formats;
    juce::ThreadPool loader { juce::ThreadPoolOptions {}.withNumberOfThreads (1).withThreadName ("Clinamen loader") };

    JUCE_DECLARE_WEAK_REFERENCEABLE (Model)
    JUCE_DECLARE_NON_COPYABLE (Model)
};

} // namespace clinamen
