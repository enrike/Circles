// Clinamen — model (message thread): the pads, the sounds and the selection, with or without an editor, and the way to the engine.
// It lives in the AudioProcessor. Its sessions and its part of the plugin's state: ModelSessions.cpp. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>

#include <map>
#include <optional>

#include "dsp/BuiltInSounds.h"
#include "dsp/EngineControl.h"
#include "SampleRecorder.h"
#include "ixi/look/BackImage.h"
#include "ixi/session/SessionStore.h"

namespace clinamen
{

constexpr float MASTER_MIN_DB = -60.0f;                       // and below: silence
constexpr float MASTER_DEFAULT_DB = -1.9382003f;              // the web's 0.8
constexpr float DEFAULT_PAD_DB = -1.4f;
constexpr double HANDLE_R0 = 20.0, HANDLE_MAX = 80.0;         // units: the handle's ring (speed 0) and its longest reach past it
constexpr int MAX_SAMPLE_MINUTES = 30;                        // longer files are refused, as in Slicer (a damaged header can claim hours)

constexpr double REACH_MIN = 40.0, REACH_MAX = 600.0;         // units

// ---------------------------------------------------------------- parameters: the settings of the whole app, which a host can automate
struct ParamDef
{
    const char* id;
    const char* name;
    float min, max, def;
    const char* unit;
    enum Kind { Float, Int, Bool, Choice } kind;
};
inline constexpr ParamDef PARAMS[] = {
    { "masterVolume", "Master Volume",   MASTER_MIN_DB, 6.0f, MASTER_DEFAULT_DB, "dB", ParamDef::Float },
    { "speed",        "Speed",           0.0f,   3.0f,   1.0f,   "x",  ParamDef::Float },
    { "reach",        "Reach",           (float) REACH_MIN, (float) REACH_MAX, 200.0f, "", ParamDef::Float },
    { "bounce",       "Bounce",          0.0f,   1.0f,   0.0f,   "",   ParamDef::Bool },
    { "freeze",       "Freeze",          0.0f,   1.0f,   0.0f,   "",   ParamDef::Bool },
    { "plate",        "Plate Amount",    0.0f,   1.0f,   0.5f,   "",   ParamDef::Float },
    { "plateSize",    "Plate Size",      (float) PLATE_SIZE_MIN, (float) PLATE_SIZE_MAX, 0.5f,   "",   ParamDef::Float },
    { "plateRing",    "Plate Ring",      0.0f,   1.0f,   0.5f,   "",   ParamDef::Float },
    { "plateDamp",    "Plate Damp",      0.0f,   1.0f,   0.5f,   "",   ParamDef::Float },
    { "pitchMin",     "Pitch Range Min", -36.0f, 36.0f,  -12.0f, "st", ParamDef::Int },
    { "pitchMax",     "Pitch Range Max", -36.0f, 36.0f,  12.0f,  "st", ParamDef::Int },
    { "pitchGrid",    "Pitch Grid",      0.0f,   (float) (ixi::kNumPitchGrids - 1), 0.0f, "", ParamDef::Choice },
    { "scale",        "Scale",           0.0f,   (float) (ixi::kNumScales - 1), (float) ixi::kDefaultScale, "", ParamDef::Choice },
};
constexpr int NUM_PARAMS = (int) std::size (PARAMS);

inline juce::String formatDb (float db)
{
    return db <= MASTER_MIN_DB ? juce::String::fromUTF8 ("-\xe2\x88\x9e dB") : (db > 0 ? "+" : "") + juce::String (db, 1) + " dB";
}
juce::String formatPitch (double st, bool cents);             // cents: two decimals when it is not a whole tenth
juce::String formatPan (double pan);
juce::String noteName (int midi);
juce::String sourceName (Source);

/** How the panel writes them. */
juce::String formatSpeed (double);
juce::String formatPercent (double);
juce::String formatRing (double);                             // of the plate, seconds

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

/** A sample by its name, that is unique in the library, and its file; path: empty when it is not known. */
struct SampleRef { juce::String name, path; bool loading = false; };

/** A pad as the interface has it. Where its circle is, and what it does, comes from the engine. */
struct PadItem
{
    int id = 0;                                               // 1, 2, 3...: never used twice until a session brings other pads; its colour
    int slot = -1;                                            // in the engine
    double hx = 0.5, hy = 0.5;                                // its square, 0..1 from the top left
    double ha = 0, hm = 0;                                    // the handle: the direction of its circle (radians) and its speed (units)
    Source src = Source::Sample;
    Synth synth;
    int sampleId = 0;                                         // 0 = none
    std::optional<SampleRef> pending;                         // the sample of a session that is still loading, or missing: it is linked when it comes
    double t0 = 0, t1 = 1;
    bool reverse = false, loopXfade = false, muted = false, locked = false;
    float volDb = DEFAULT_PAD_DB;
    bool selected = false;
    bool off = false;                                         // not heard: muted, or left out by Solo. What the engine was told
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
    Model (Engine&, juce::AudioProcessorValueTreeState&);
    ~Model();

    struct Listener
    {
        virtual ~Listener() = default;
        virtual void padsChanged() {}                         // added, removed, moved, any value, selected
        virtual void padsReplaced() {}                        // a session is about to change them all: their ids begin again
        virtual void settingsChanged() {}
        virtual void libraryChanged() {}
        virtual void sessionsChanged() {}                     // the list, or the one that is selected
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
    std::atomic<double> aspect { 959.0 / 946.0 };             // the one of the window that opens first
    /** The ruler's tick, 10 cents or 50 in a low field: what Cents rounds to. */
    std::atomic<double> centsStep { 10.0 };
    /** All but the master volume. From any thread. */
    EngineParams engineParams() const noexcept;

    bool isPlaying() const { return playing.load(); }
    void togglePlay();
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    void setParam (const char* id, float value);              // as an edit of the user, with its gesture
    // a slider: the host records it as one gesture
    void beginParam (const char* id) { apvts.getParameter (id)->beginChangeGesture(); }
    void moveParam (const char* id, float value);
    void endParam (const char* id)   { apvts.getParameter (id)->endChangeGesture(); }
    const juce::NormalisableRange<float>& paramRange (const char* id) const { return apvts.getParameter (id)->getNormalisableRange(); }
    bool isFrozen() const   { return param ("freeze") >= 0.5f; }
    bool isBouncing() const { return param ("bounce") >= 0.5f; }
    void setFreeze (bool on) { setParam ("freeze", on ? 1.0f : 0.0f); }
    void setBounce (bool on) { setParam ("bounce", on ? 1.0f : 0.0f); }

    // ---- of the interface only ----
    juce::Colour background = juce::Colours::white;
    bool guides = true, padAnimation = true, padOutline = false, sand = true;
    void setGuides (bool);
    void setSand (bool on)         { sand = on; notifySettings(); }
    void setPadAnimation (bool on) { padAnimation = on; notifySettings(); }
    void setPadOutline (bool on)   { padOutline = on; notifySettings(); }
    void setBackground (juce::Colour c) { background = c.withAlpha (1.0f); notifySettings(); }

    // ---- the panel: shown or not, the cards that are open, and their order when the user has changed it (docs/DECISIONS.md) ----
    bool panelShown = true;
    void setPanelShown (bool on)   { panelShown = on; notifySettings(); }
    std::map<juce::String, bool> cardOpen;                    // by the name of the card; the others, as the first time
    /** The first time: all but the ones that are used now and then (guide §3). */
    static bool isCardOpenAtFirst (const juce::String& name) { return name != "sess" && name != "smp"; }
    bool isCardOpen (const juce::String& name) const { const auto it = cardOpen.find (name); return it != cardOpen.end() ? it->second : isCardOpenAtFirst (name); }
    void setCardOpen (const juce::String& name, bool on) { cardOpen[name] = on; notifySettings(); }
    juce::StringArray cardOrder;                              // empty: that of the app

    // ---- the user's picture behind the field (guide §3). It is only seen ----
    struct FieldImage
    {
        juce::var link;                                       // as the sessions have it: { name, path }, or { name, data } from the web. Never changed in place: another object is another image (getListXml)
        float amount = ixi::BackImage::kDefaultAmount;
        bool crop = false;
        ixi::BackImage::Picture picture;                      // not valid: still being read, or it could not be found
        uint32_t serial = 0;                                  // +1 with every picture
    };
    const FieldImage& getImage() const { return image; }
    bool hasImage() const { return image.link.isObject(); }
    juce::String imageName() const { return image.link["name"].toString(); }
    /** Reads a PNG or JPG in the background. One that cannot be read leaves the one that there was. */
    void loadImage (const juce::File&);
    void removeImage();
    /** The one of a session: { name, path or data, amount, fit }, or none. */
    void setImage (const juce::var&, const juce::File& sessionFile);
    void setImageAmount (float a)  { image.amount = juce::jlimit (0.0f, 1.0f, a); notifySettings(); }
    void setImageCrop (bool on)    { image.crop = on; notifySettings(); }
    static bool isImageFile (const juce::File& f) { return f.hasFileExtension (ixi::BackImage::kExtensions) && ! f.isDirectory(); }
    /** By the colour and the image together: what goes on top is white on a dark field. */
    bool isFieldDark() const;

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

    // what the panel's cards do; they act on the selected pads, or on all of them with none selected (guide §3)
    std::vector<int> cardIds() const;
    /** ALL PADS, 3 PADS, PAD #1, NO PADS. */
    juce::String cardText() const;
    bool cardIsAll() const { return pads.size() > 1 && cardIds().size() == pads.size(); }
    /** The one whose values the cards show: the last one clicked, or the first of all. */
    const PadItem* primary() const;                           // selected; nullptr with none
    const PadItem* shown() const { return primary() != nullptr ? primary() : pads.empty() ? nullptr : &pads.front(); }
    bool solo = false;                                        // only the selected pads are heard. Never saved
    void setSolo (bool);
    void setSource (Source);
    /** One of the settings of the sources, on every pad of the card; New Pad takes it too. */
    void setSynth (const std::function<void (Synth&)>&);
    /** The loudest one gets this and the others keep their difference with it, also after having been at the bottom. */
    void setVolumes (float db);
    float loudest() const;
    void newPad();
    void removeCardPads()     { removePads (cardIds()); }
    void resetPositions();
    void scramble (bool squares, bool circles);
    void scrambleVectors();
    /** The settings, the places of the pads and the cards of the panel. The sounds stay. */
    void resetToDefault();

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
    bool hasSample (const PadItem& p) const { return p.src == Source::Sample && (getSample (p.sampleId) != nullptr || p.pending); }
    /** Also of a sample that has not come. */
    juce::String soundName (const PadItem&) const;
    juce::String padsText (const std::vector<int>& ids) const;      // "pad 3", "4 pads"

    double pitchOf (const PadItem&) const;                    // semitones, by the height of its circle and the grid
    double panOf (const PadItem& p) const { return juce::jlimit (-1.0, 1.0, p.x * 2 - 1); }
    juce::String describe (const PadItem&) const;             // its note, pitch and pan now

    // ---- library ----
    std::vector<std::unique_ptr<SampleItem>> library;
    const SampleItem* getSample (int id) const;
    int lastSampleId = 0;                                     // for the next empty pad that is clicked, and for New Pad
    int armedSampleId = 0;                                    // just loaded: the next pad that is clicked takes it, whatever it has
    Synth lastSynth;                                          // the last ones chosen, for New Pad
    Source lastSource = Source::Lines;
    /** Chosen in the menu of the card: the pads of the card play it. */
    void chooseSample (int sampleId);
    /** The pads that use it are left empty. */
    void deleteSample (int id);
    void deleteAllSamples();
    /** Reads audio files in the background. `onto`: the first one goes to those pads (a drop on a pad, its menu). Without it one file goes to the
        selected pads and to the next one that is clicked, and several go to the empty ones. */
    void importAudioFiles (const juce::Array<juce::File>&, std::optional<std::vector<int>> onto = {});
    bool isLoading() const { return loading > 0; }
    static bool isAudioFile (const juce::File&);

    // ---- SAMPLING: what is recorded comes to the library as a file does. Its settings are the app's, not the sessions' ----
    SampleRecorder recorder;
    RecSource recSource() const           { return (RecSource) recorder.source.load(); }
    void setRecSource (RecSource);                            // not while it records
    float recGainDb() const               { return recorder.gainDb[(int) recSource()].load(); }
    void setRecGainDb (float db)          { recorder.gainDb[(int) recSource()] = juce::jlimit (REC_GAIN_MIN, REC_GAIN_MAX, db); notifySettings(); }
    void setRecStartAtDb (float db)       { recorder.startAtDb = juce::jlimit (REC_START_OFF, 0.0f, db); notifySettings(); }
    bool recIntoSelected = false;                             // or to the next pad that is clicked
    void setRecIntoSelected (bool on)     { recIntoSelected = on; notifySettings(); }
    void toggleSampling();
    /** For the processor's timer: a recording ends by itself after a minute. */
    void checkSampling();
    juce::File recordingsDir;                                 // empty: Music/Clinamen/recordings (the tests use another)

    // ---- the engine ----
    EngineControl control;                                    // the pads and the samples go to the engine through it
    const Status& status;
    /** Brings what the engine says to the pads; for the editor's timer. True when something has changed. */
    bool readEngine();

    // ---- sessions (ModelSessions.cpp): the web's format, with the path of every sample ----
    ixi::SessionStore store { "Clinamen" };
    juce::var toSessionJson() const;
    /** Settings, pads and samples. Without the key `samples` (a preset) the user's sounds and background image stay. It never touches Play. */
    bool applySessionJson (const juce::var&, const juce::File& sessionFile);
    /** Applies one of the list. Returns what to say (an error: store.messageIsError). */
    juce::String selectSession (int index);
    /** Eight pads with Lines and the settings of the start. The samples and the volume stay. */
    void newSession();
    /** For the name of a new file: the sound of the pad that is shown. */
    juce::String sessionSound() const;
    void notifySessions() { listeners.call ([] (Listener& l) { l.sessionsChanged(); }); }
    /** For the plugin's state: the session, without what the image links or carries, and what the app remembers of its interface. */
    juce::ValueTree toValueTree() const;
    /** And the list of sessions with the image, that may be big: its XML is made only when one of them is another. */
    const juce::String& getListXml() const;
    void fromValueTree (const juce::ValueTree& model, const juce::ValueTree& list);

private:
    struct Loaded { juce::String name, path; SampleData data; std::vector<float> peaks; };
    struct Problems { juce::StringArray tooLong, noMemory, unread; };
    struct LoadFor                                            // what the files are for, decided when they are asked for
    {
        std::optional<std::vector<int>> onto;
        std::vector<int> selected;
        uint32_t pads = 0;                                    // padsSerial: other pads have come since when it is not the same
        uint32_t session = 0;                                 // not 0: the samples of a session, sessionLoads
        bool recorded = false, limit = false;                 // it comes from SAMPLING; and the minute ended
    };
    void loadFiles (const juce::Array<juce::File>&, LoadFor);
    void onFilesLoaded (std::vector<Loaded>, const Problems&, const LoadFor&);
    void onSessionLoaded (std::vector<Loaded>, const Problems&);
    void tellProblems (const Problems&);
    int addToLibrary (Loaded);
    void stopSampling (bool limit);
    juce::File nextRecording() const;
    void giveRecording (int sampleId, const std::vector<int>& selected, bool limit);
    /** The pads that waited for a sample get it, with the region that they had. */
    void linkPending();
    void startPads (bool withSamples);
    void measureDistances();
    juce::Point<double> clusterPlace (int index) const;       // 0..1
    void placePad (PadItem&, int index);
    int addPad (PadItem);                                     // as it is, but its id and its slot
    void sendCircle (int id, double x, double y);
    void straighten (int id);
    std::vector<int> movable();                               // of the card, without the locked ones; says so when there are none
    void tellMutes();
    void takeParams();
    void notifyPads()     { tellMutes(); listeners.call ([] (Listener& l) { l.padsChanged(); }); }
    void notifySettings() { takeParams(); listeners.call ([] (Listener& l) { l.settingsChanged(); }); }

    juce::AudioProcessorValueTreeState& apvts;
    std::array<const std::atomic<float>*, NUM_PARAMS> raw {};
    std::array<float, NUM_PARAMS> seenParams {};              // the host changes them too: the editor hears of it
    struct Mix { int id; float difference, now; };
    std::vector<Mix> mix;

    // the image
    FieldImage image;
    juce::String imageKey;                                    // what the picture was read from
    uint32_t imageRequest = 0;                                // only the last one that was asked for counts
    static juce::String imageKeyOf (const juce::File&);
    void clearImage();
    void readImage (std::function<ixi::BackImage::Picture()> read, std::function<void (ixi::BackImage::Picture)> done);
    void setPicture (ixi::BackImage::Picture);
    juce::var imageToJson() const;

    // sessions
    void applySettings (const juce::var& session);
    void setParams (const std::map<juce::String, float>&);    // one notice for all
    void clearPads();
    struct Wanted { SampleRef ref; int id = 0; bool used = false; };
    Wanted findWanted (SampleRef, const juce::File& sessionFile, juce::Array<juce::File>& toLoad);
    int findSample (const SampleRef&) const;                  // 0: it is not in the library
    int addBuiltIn (const juce::String& name);                // 0: there is none with that name
    void dropSample (int id);
    void readPads (const juce::var& session, const juce::File& sessionFile);
    struct Circle { double x, y, sx, sy; };
    Circle circleNow (const PadItem&) const;                  // also with nobody reading the engine
    struct Outcome { int loading = 0; juce::StringArray missing; bool noPads = false; juce::String image; } outcome;    // of the last session applied; image: the one that was not found
    mutable juce::String listXml;
    mutable std::vector<std::pair<juce::String, juce::var>> listSeen;           // what listXml has; it keeps the objects, so that no other one can be in their place
    bool restoring = false;                                   // the plugin's state: the parameters come from the host's part of it
    std::vector<SampleRef> awaited;                           // samples of the session that are not in the library: loading, or missing
    std::optional<SampleRef> awaitedActive;                   // the one for new pads, when it is among them
    uint32_t padsSerial = 0;                                  // +1 when a session changes all the pads
    std::atomic<uint32_t> sessionLoads { 0 };                 // +1 with every session that brings samples: the ones of the session before are not wanted any more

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
