// Clinamen — tests of the background image, of SAMPLING and of Rec WAV. Part of clinamen_plugin_tests. Everything here waits for other threads: it goes in steps, with the message loop.
// SPDX-License-Identifier: GPL-3.0-or-later
#include "field_tests.h"
#include "PluginEditor.h"

#include <thread>

using namespace juce;
using namespace clinamen;

namespace
{
/** An app with its window, and what it says. */
struct Bench : Model::Listener
{
    Bench()
    {
        proc.enableAllBuses();                                 // as the Standalone: with an input
        proc.prepareToPlay (48000, 512);
        editor.setSize (1280, 990);
        model.addListener (this);
    }
    ~Bench() override { model.removeListener (this); }
    void toast (const String& s, bool isError) override { last = s; error = isError; }
    template <class C> C& card() { for (auto* c : editor.getPanel().stack.getCards()) if (auto* p = dynamic_cast<C*> (c)) return *p; std::abort(); }
    /** The colour of the field at a place with nothing on it, 0..1. */
    Colour seen (float x, float y)
    {
        auto& f = editor.getField();
        const auto shot = f.createComponentSnapshot (f.getLocalBounds(), true, 1.0f);
        return shot.getPixelAt (roundToInt (x * (float) f.getWidth()), roundToInt (y * (float) f.getHeight()));
    }
    std::unique_ptr<ClinamenProcessor> made = std::make_unique<ClinamenProcessor>();      // not on the stack: 150 KB each, and Windows gives 1 MB
    ClinamenProcessor& proc = *made;
    ClinamenEditor editor { proc };
    Model& model = proc.model;
    String last;
    bool error = false;
};

struct Media
{
    File folder, shots;
    std::unique_ptr<Bench> app, other;
    MemoryBlock state;
    int step = 0, waited = 0;
};
std::unique_ptr<Media> media;

/** To look at it. */
void picture (Media& t, const String& name)
{
    if (t.shots == File()) return;
    auto& e = t.app->editor;
    const auto f = t.shots.getChildFile (name + ".png");
    f.deleteFile();
    FileOutputStream os (f);
    PNGImageFormat().writeImageToStream (e.createComponentSnapshot (e.getLocalBounds()), os);
}

/** Left half of one colour, right half of another. */
MemoryBlock png (Colour left, Colour right)
{
    Image image (Image::RGB, 400, 100, true);
    {
        Graphics g (image);
        g.fillAll (left);
        g.setColour (right);
        g.fillRect (200, 0, 200, 100);
    }
    MemoryOutputStream out;
    PNGImageFormat().writeImageToStream (image, out);
    return out.getMemoryBlock();
}

bool like (Colour a, Colour b) { return std::abs (a.getRed() - b.getRed()) + std::abs (a.getGreen() - b.getGreen()) + std::abs (a.getBlue() - b.getBlue()) < 9; }

/** One step: false until what it waits for has come. */
bool imageStep (const Check& check, Media& t, int step)
{
    auto& a = *t.app;
    auto& m = a.model;
    auto& card = a.card<SettingsCard>();
    const auto score = t.folder.getChildFile ("score.png");
    switch (step)
    {
        case 0:
        {
            check (! m.hasImage() && card.imageBtn.getButtonText() == "Load Image" && ! card.imageDelete.isVisible() && ! card.amount.slider.isVisible(), "without an image SETTINGS shows only Load Image");
            m.setSand (false);
            m.setGuides (false);
            score.replaceWithData (png (Colours::black, Colours::red).getData(), png (Colours::black, Colours::red).getSize());
            t.folder.getChildFile ("bad.png").replaceWithText ("this is not a picture");
            const StringArray dropped { score.getFullPathName() };
            check (a.editor.isInterestedInFileDrag (dropped) && ! a.editor.isInterestedInFileDrag ({ "/x/notes.txt" }), "the window takes images");
            a.editor.filesDropped (dropped, 480, 480);
            return true;
        }
        case 1:
        {
            if (! m.hasImage()) return false;
            check (a.last == "Background image: score.png" && ! a.error && card.imageBtn.getButtonText() == "score.png" && card.imageDelete.isVisible() && card.amount.slider.isVisible() && card.fit.sw.isVisible(),
                   "one that is dropped is the background, and SETTINGS shows its name, Amount and Fit");
            check (like (a.seen (0.05f, 0.95f), Colours::white.interpolatedWith (Colours::black, 0.35f)) && ! m.isFieldDark(), "at 35 % over the colour");
            m.setImageAmount (1);
            check (like (a.seen (0.05f, 0.95f), Colours::black) && like (a.seen (0.95f, 0.95f), Colours::red) && m.isFieldDark(), "at 100 % only the image, and the field is dark");
            check (like (a.seen (0.3f, 0.95f), Colours::black) && like (a.seen (0.7f, 0.95f), Colours::red), "Stretch: whole");
            m.setImageCrop (true);
            check (like (a.seen (0.05f, 0.95f), Colours::black) && card.fit.sw.isVisible(), "Crop: it fills the field");
            a.editor.setSize (1280, 1400);
            m.setGuides (true);
            picture (t, "image");
            m.setGuides (false);
            a.editor.setSize (1280, 990);
            const auto now = m.toSessionJson()["image"];
            check (now["path"].toString() == score.getFullPathName() && now["name"].toString() == "score.png" && ! now.hasProperty ("data") && now["fit"].toString() == "crop" && exactlyEqual ((double) now["amount"], 1.0),
                   "a session links it");
            const auto list = m.getListXml();
            m.setImageAmount (0.5f);
            check (m.getListXml() == list && list.contains ("score.png"), "Amount does not make the list of the state again");
            a.proc.getStateInformation (t.state);
            m.loadImage (t.folder.getChildFile ("bad.png"));
            a.last = {};
            return true;
        }
        case 2:
        {
            if (a.last.isEmpty()) return false;
            check (a.error && a.last.contains ("bad.png") && m.imageName() == "score.png" && m.getImage().picture.ok(), "one that cannot be read: an error in red, and the other stays");
            t.other = std::make_unique<Bench>();
            t.other->proc.setStateInformation (t.state.getData(), (int) t.state.getSize());
            return true;
        }
        case 3:
        {
            auto& b = t.other->model;
            if (! b.getImage().picture.ok()) return false;
            check (b.imageName() == "score.png" && approximatelyEqual (b.getImage().amount, 0.5f) && b.getImage().crop, "the plugin's state brings it back, with its Amount and Fit");
            const auto serial = b.getImage().serial;
            t.other->proc.setStateInformation (t.state.getData(), (int) t.state.getSize());
            check (b.getImage().serial == serial, "the same one again is not read again");
            // moved together with its session
            const auto away = t.folder.getChildFile ("away");
            away.createDirectory();
            away.getChildFile ("mine.json").replaceWithText (JSON::toString (m.toSessionJson()));
            score.moveFileTo (away.getChildFile ("score.png"));
            check (b.applySessionJson (JSON::parse (away.getChildFile ("mine.json")), away.getChildFile ("mine.json")), "a session that moved with its image");
            return true;
        }
        case 4:
        {
            auto& b = t.other->model;
            if (! b.getImage().picture.ok()) return false;
            check (b.toSessionJson()["image"]["path"].toString() == t.folder.getChildFile ("away/score.png").getFullPathName(), "finds it there, and saves the new path");
            // nowhere
            t.other->proc.setStateInformation (t.state.getData(), (int) t.state.getSize());
            check (! b.getImage().picture.ok() && t.other->error && t.other->last == "Background image not found: score.png" && ! b.isFieldDark(), "not found: the plain colour, and it is told: " + t.other->last);
            check (b.toSessionJson()["image"]["path"].toString() == score.getFullPathName(), "saved again, the link is not lost");
            // from the web: a copy inside
            const auto bytes = png (Colours::blue, Colours::blue);
            auto o = std::make_unique<DynamicObject>();
            o->setProperty ("name", "web.png");
            o->setProperty ("amount", 1);
            o->setProperty ("fit", "stretch");
            o->setProperty ("data", "data:image/png;base64," + Base64::toBase64 (bytes.getData(), bytes.getSize()));
            b.setImage (var (o.release()), {});
            b.setSand (false);
            b.setGuides (false);
            return true;
        }
        case 5:
        {
            auto& b = t.other->model;
            if (! b.getImage().picture.ok()) return false;
            check (like (t.other->seen (0.05f, 0.95f), Colours::blue), "the copy inside a session of the web is seen");
            check (b.toSessionJson()["image"]["data"].toString().startsWith ("data:image/png;base64,") && ! b.toSessionJson()["image"].hasProperty ("path"), "and kept when it is saved again");
            b.selectSession (0);
            check (b.hasImage(), "a preset leaves it");
            b.loadImage (t.folder.getChildFile ("away/score.png"));
            b.newSession();
            check (! b.hasImage(), "a new session does not");
            t.waited = 0;
            return true;
        }
        case 6:
            if (++t.waited < 20) return false;
            check (! t.other->model.hasImage(), "nor does one that was still being read come back");
            card.imageDelete.onClick();
            check (! m.hasImage() && a.last == "Background image removed" && ! card.amount.slider.isVisible() && like (a.seen (0.05f, 0.95f), Colours::white), "the cross removes it");
            t.other.reset();
            return true;
        default: return true;
    }
}
constexpr int IMAGE_STEPS = 7;

// ---------------------------------------------------------------- SAMPLING
/** Blocks with that at the input; the loudest of the output. */
float run (Bench& a, int blocks, float input = 0)
{
    AudioBuffer<float> buf (2, 512);
    MidiBuffer midi;
    float peak = 0;
    for (int i = 0; i < blocks; ++i)
    {
        FloatVectorOperations::fill (buf.getWritePointer (0), input, 512);
        FloatVectorOperations::fill (buf.getWritePointer (1), -input / 2, 512);
        a.proc.processBlock (buf, midi);
        peak = std::max (peak, buf.getMagnitude (0, 512));
    }
    a.model.control.update();
    a.model.readEngine();
    return peak;
}

std::unique_ptr<AudioFormatReader> reader (const File& f)
{
    return std::unique_ptr<AudioFormatReader> (WavAudioFormat().createReaderFor (f.createInputStream().release(), true));
}

/** The recorder alone. */
void recorder (const Check& check, const File& folder)
{
    std::vector<float> low (64, 0.01f), loud (64, 0.5f);
    const auto file = folder.getChildFile ("alone.wav");
    String error;
    SampleRecorder r;
    r.process (loud.data(), loud.data(), 64);
    check (! r.isActive(), "the recorder before prepare() comes back at once");
    r.prepare (48000, 64);
    AudioBuffer<float> in (2, 64), got (2, 544);
    for (int i = 0; i < 64; ++i) { in.setSample (0, i, 0.1f); in.setSample (1, i, -0.05f); }
    const auto level = [&] (RecSource s, int inputs, float a, float b)
    {
        float x = 0, y = 0;
        r.source = (int) s;
        r.captureInput (in, inputs, 64);
        r.process (loud.data(), nullptr, 64);
        r.takePeaks (x, y);
        return std::abs (x - a) < 0.003f && std::abs (y - b) < 0.003f;
    };
    r.takePeaks (got.getWritePointer (0)[0], got.getWritePointer (1)[0]);
    const float up = Decibels::decibelsToGain (12.4f);
    check (level (RecSource::Input1, 2, 0.1f, 0.1f) && level (RecSource::Input2, 2, 0.05f, 0.05f) && level (RecSource::Input12, 2, 0.1f, 0.05f)
           && level (RecSource::Output, 2, 0.5f * up, 0.5f * up) && level (RecSource::InputPlusOutput, 2, 0.6f * up, 0.45f * up), "the five sources, each with its gain");
    check (level (RecSource::Input2, 1, 0, 0) && level (RecSource::Input12, 1, 0.1f, 0.1f) && level (RecSource::Input1, 0, 0, 0), "with one input, or none, too");

    // Start at: the 10 ms before it are kept
    r.source = (int) RecSource::Output;
    r.gainDb[(int) RecSource::Output] = 0;
    r.startAtDb = -20;
    check (r.start (file, error) && r.getState() == SampleRecorder::State::Waiting, "it waits for the Start at level " + error);
    for (int i = 0; i < 100; ++i) r.process (low.data(), low.data(), 64);
    check (r.getState() == SampleRecorder::State::Waiting && r.seconds() <= 0, "with less than that nothing is recorded");
    r.process (loud.data(), loud.data(), 64);
    check (r.getState() == SampleRecorder::State::Recording && r.stop() == file, "it starts by itself");
    auto done = reader (file);
    check (done != nullptr && done->lengthInSamples == 480 + 64 && done->numChannels == 2 && done->bitsPerSample == 32 && done->usesFloatingPointData, "with the 10 ms before, in 32-bit floating point");
    if (done != nullptr) done->read (&got, 0, 544, 0, true, true);
    check (std::abs (got.getSample (0, 479) - 0.01f) < 1e-6f && std::abs (got.getSample (0, 480) - 0.5f) < 1e-6f, "and the attack is whole");
    done.reset();

    file.deleteFile();
    r.startAtDb = REC_START_OFF;
    r.gainDb[(int) RecSource::Output] = 24;
    r.start (file, error);
    for (int i = 0; i < 4; ++i) r.process (loud.data(), loud.data(), 64);
    r.stop();
    done = reader (file);
    if (done != nullptr) done->read (&got, 0, 256, 0, true, true);
    check (got.getMagnitude (0, 200, 56) > 7.8f, "over 0 dBFS nothing is cut");
    done.reset();

    file.deleteFile();
    r.start (file, error);
    check (r.stop() == File() && ! file.existsAsFile(), "with nothing recorded no file is left");

    r.start (file, error);
    std::vector<float> second (48000, 0.25f);
    for (int i = 0; i < 61; ++i)                               // no faster than the disk
    {
        r.process (second.data(), second.data(), 48000);
        Thread::sleep (12);
    }
    check (r.hasReachedLimit() && r.isActive(), "after a minute it asks to be stopped");
    r.stop();
    done = reader (file);
    check (done != nullptr && done->lengthInSamples == 60 * 48000, "and the file has exactly that: " + String (done != nullptr ? done->lengthInSamples : 0));
    done.reset();
    file.deleteFile();

    // stopped just when the sound gets to Start at: with a plain store it went on recording, without a file (as SpinDrum)
    r.startAtDb = -20;
    std::atomic<bool> end { false };
    std::atomic<int> blocks { 0 };
    std::thread audio ([&] { while (! end) { r.process (loud.data(), loud.data(), 64); ++blocks; } });
    int stuck = 0;
    auto& random = juce::Random::getSystemRandom();
    for (int i = 0; i < 4000; ++i)
    {
        r.start (file, error);
        for (volatile int k = random.nextInt (600); k > 0;) k = k - 1;
        r.stop();
        const int seen = blocks;
        while (blocks < seen + 2) std::this_thread::yield();   // the block that was being done has ended
        if (r.isActive()) { ++stuck; r.stop(); }
        file.deleteFile();
    }
    end = true;
    audio.join();
    check (stuck == 0, "stopped just when the sound arrives, it is stopped (" + String (stuck) + " of 4000 went on)");
}

float loudness = 0;

bool samplingStep (const Check& check, Media& t, int step)
{
    auto& a = *t.app;
    auto& m = a.model;
    auto& card = a.card<SamplingCard>();
    const auto press = [&a] (int key) { a.editor.keyPressed (key == 'r' ? KeyPress ('r', {}, 'r') : KeyPress (key)); a.editor.keyStateChanged (false); };
    if (m.isLoading()) return false;
    switch (step)
    {
        case 0:
        {
            recorder (check, t.folder);
            m.recordingsDir = t.folder.getChildFile ("recordings");
            m.recordingsDir.createDirectory();
            m.recordingsDir.getChildFile ("rec-004.wav").replaceWithText ("an older one");
            check (! card.isOpen() && card.meter.isVisible() && card.meter.getWidth() > 60 && card.badge.getText() == "READY" && m.recSource() == RecSource::Output && ! card.button.isVisible(),
                   "SAMPLING is closed the first time, and still shows its meter and READY");
            m.setCardOpen ("smp", true);
            check (card.button.isVisible() && card.intoTag.getText() == "NEXT PAD CLICKED" && card.gain.value.getText() == "+12.4 dB" && card.startAt.value.getText() == "off", "open, its controls");
            run (a, 20);
            press ('r');
            run (a, 100);
            card.tick();
            check (m.recorder.isActive() && card.badge.getText().endsWith ("REC 0:01.0") && ! card.sourceBox.isEnabled() && card.button.getButtonText().contains ("Stop"), "R starts, and the card tells the time: " + card.badge.getText());
            a.editor.setSize (1280, 1400);
            picture (t, "sampling");
            a.editor.setSize (1280, 990);
            m.setRecSource (RecSource::Input1);
            check (m.recSource() == RecSource::Output, "the source stays while it records");
            press (KeyPress::escapeKey);
            check (m.recorder.isActive(), "Esc does not stop it");
            press ('r');
            check (! m.recorder.isActive() && card.badge.getText() == "READY", "R stops it");
            return true;
        }
        case 1:
        {
            const auto& s = *m.library.back();
            check (s.name == "rec-005.wav" && File (s.path).existsAsFile() && std::abs (s.seconds - 512 * 100 / 48000.0) < 1e-3, "it is in the library, with the next number, and with its file");
            check (m.armedSampleId == s.id && a.last == String::fromUTF8 ("rec-005.wav (1.1 s) added \xc2\xb7 click a pad to give it this sound"), "it waits for the next pad that is clicked: " + a.last);
            check (std::none_of (m.pads.begin(), m.pads.end(), [&] (auto& p) { return p.sampleId == s.id; }), "and nobody has it yet");
            m.recordingsDir.getChildFile ("rec-005.wav").deleteFile();       // free on the disk, taken in the library
            m.setRecIntoSelected (true);
            check (card.intoTag.getText() == "SELECTED PAD", "Into selected says so");
            const int one = m.pads[1].id, two = m.pads[3].id;
            m.select ([=] (const PadItem& p) { return p.id == one || p.id == two; });
            press ('r');
            run (a, 50);
            press ('r');
            m.selectOnly (m.pads[0].id);                       // too late
            return true;
        }
        case 2:
        {
            const auto& s = *m.library.back();
            check (s.name == "rec-006.wav" && m.pads[1].sampleId == s.id && m.pads[3].sampleId == s.id && m.pads[0].sampleId != s.id && m.pads[1].src == Source::Sample, "Into selected: the ones that were selected get it");
            m.setRecSource (RecSource::Input12);
            check (std::abs (m.recGainDb()) < 1e-6f, "each source has its gain");
            m.setRecStartAtDb (-10);
            press ('r');
            run (a, 20, 0.1f);
            card.tick();
            check (card.badge.getText() == "WAITING" && card.button.getButtonText().startsWith ("Waiting"), "it waits, and says so");
            press ('r');
            check (a.last == "Sampling stopped: nothing reached the Start at level" && ! a.error, a.last);
            m.setRecGainDb (-3.5f);
            m.setRecStartAtDb (-21);
            MemoryBlock state;
            a.proc.getStateInformation (state);
            {
                Bench other;
                other.proc.setStateInformation (state.getData(), (int) state.getSize());
                auto& b = other.model;
                check (b.recSource() == RecSource::Input12 && std::abs (b.recGainDb() + 3.5f) < 1e-4f && std::abs (b.recorder.gainDb[(int) RecSource::Output].load() - 12.4f) < 1e-4f
                       && std::abs (b.recorder.startAtDb.load() + 21) < 1e-4f && b.recIntoSelected, "its settings are in the plugin's state");
            }
            check (! JSON::toString (m.toSessionJson()).contains ("\"recGain"), "and not in the sessions");
            m.setRecStartAtDb (REC_START_OFF);
            m.recorder.captureInput (AudioBuffer<float> (2, 512), 0, 512);
            press ('r');
            check (! m.recorder.isActive() && a.error && a.last.startsWith ("No audio input"), "without an input it says it, in red");

            // sampled into the pad that plays it, four times in a row: the level stays (guide §6)
            m.setRecSource (RecSource::Output);
            std::vector<int> all;
            for (auto& p : m.pads) all.push_back (p.id);
            m.removePads (all);
            m.setParam ("plate", 0);
            const auto tone = t.folder.getChildFile ("tone.wav");
            WavFile w;
            String error;
            w.open (tone, 48000, 1, 32, error);
            std::vector<float> wave (48000);
            for (size_t i = 0; i < wave.size(); ++i) wave[i] = 0.25f * (float) std::sin (MathConstants<double>::twoPi * 480 * (double) i / 48000);
            const float* data[] = { wave.data() };
            w.write (data, 48000);
            w.close();
            PadItem p;                                         // two circles in the same place, as loud as they get; one is not heard
            p.src = Source::Sample;
            const int heard = m.createPad (p);
            p.muted = true;
            m.createPad (p);
            m.selectOnly (heard);
            m.importAudioFiles ({ tone }, std::vector<int> { heard });
            return true;
        }
        case 3: case 4: case 5: case 6: case 7:
        {
            run (a, 200);
            const float now = Decibels::gainToDecibels (run (a, 100));
            if (step == 3) loudness = now;
            else check (std::abs (now - loudness) < 1, "the output sampled into its pad, time " + String (step - 3) + ": " + String (loudness, 2) + " -> " + String (now, 2) + " dBFS");
            if (step == 7) return true;
            press ('r');
            run (a, 100);
            press ('r');
            return true;
        }
        default: return true;
    }
}
constexpr int SAMPLING_STEPS = 8;

void recWav (const Check& check, Media& t)
{
    auto& a = *t.app;
    a.proc.recordDir = t.folder.getChildFile ("wav");
    Button* button = nullptr;
    const std::function<void (Component&)> look = [&] (Component& c)
    {
        for (auto* k : c.getChildren()) { if (auto* b = dynamic_cast<Button*> (k); b != nullptr && b->getButtonText() == "Rec WAV") button = b; look (*k); }
    };
    look (a.editor);
    check (button != nullptr && button->isVisible(), "the bar has Rec WAV");
    if (button == nullptr) return;
    button->onClick();
    const auto file = a.proc.recordingFile();
    check (a.proc.isRecording() && a.last == "Recording to " + file.getFileName() && file.getFileName().startsWith ("clinamen_20") && button->getButtonText() == "Stop Rec 00:00", "it says where it records: " + a.last);
    AudioBuffer<float> all (2, 200 * 512), buf (2, 512), got (2, 200 * 512);
    MidiBuffer midi;
    for (int i = 0; i < 200; ++i)
    {
        a.proc.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) all.copyFrom (c, i * 512, buf, c, 0, 512);
        if (i % 50 == 0) Thread::sleep (10);
    }
    check (std::abs (a.proc.recordingSeconds() - 200 * 512 / 48000.0) < 1e-6, "every block counts");
    button->onClick();
    check (! a.proc.isRecording() && a.last == "Recording saved to " + file.getFullPathName() && button->getButtonText() == "Rec WAV", "and where it is saved");
    {
        const auto done = reader (file);
        check (done != nullptr && done->lengthInSamples == 200 * 512 && done->numChannels == 2 && done->bitsPerSample == 24 && approximatelyEqual (done->sampleRate, 48000.0), "24-bit stereo, whole");
        if (done != nullptr) done->read (&got, 0, 200 * 512, 0, true, true);
        float worst = 0;
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 200 * 512; ++i) worst = std::max (worst, std::abs (got.getSample (c, i) - all.getSample (c, i)));
        check (all.getMagnitude (0, 200 * 512) > 0.01f && worst < 1e-6f, "it is what was heard");
    }
    button->onClick();
    const auto none = a.proc.recordingFile();
    button->onClick();
    check (a.last == "Nothing was recorded" && ! none.existsAsFile() && none != file, "with nothing recorded, no file is left");
    t.folder.getChildFile ("in the way").replaceWithText ("a file, not a folder");
    a.proc.recordDir = t.folder.getChildFile ("in the way").getChildFile ("wav");
    button->onClick();
    check (! a.proc.isRecording() && a.error && a.last.startsWith ("Cannot record: "), "a folder that cannot be made: " + a.last);

    ClinamenProcessor mono;
    auto layout = mono.getBusesLayout();
    layout.outputBuses.getReference (0) = AudioChannelSet::mono();
    mono.setBusesLayout (layout);
    mono.prepareToPlay (48000, 512);
    mono.recordDir = t.folder.getChildFile ("wav");
    String error;
    mono.startRecording (error);
    AudioBuffer<float> one (1, 512);
    for (int i = 0; i < 40; ++i) mono.processBlock (one, midi);
    const auto saved = mono.stopRecording();
    const auto done = reader (saved);
    AudioBuffer<float> both (2, 512);
    if (done != nullptr) done->read (&both, 0, 512, 39 * 512, true, true);
    float apart = 0;
    for (int i = 0; i < 512; ++i) apart = std::max (apart, std::abs (both.getSample (0, i) - one.getSample (0, i)) + std::abs (both.getSample (1, i) - one.getSample (0, i)));
    check (done != nullptr && done->numChannels == 2 && one.getMagnitude (0, 512) > 0.01f && apart < 1e-6f, "a mono output goes to both channels");
}
} // namespace

void mediaTests (const File& shots)
{
    media = std::make_unique<Media>();
    media->shots = shots;
    media->folder = File::createTempFile ("clinamen-media");
    media->folder.createDirectory();
    media->app = std::make_unique<Bench>();
}

bool mediaTestsDone (const Check& check)
{
    auto& t = *media;
    if (t.step < IMAGE_STEPS) { if (imageStep (check, t, t.step)) ++t.step; return false; }
    if (const int s = t.step - IMAGE_STEPS; s < SAMPLING_STEPS) { if (samplingStep (check, t, s)) ++t.step; return false; }
    recWav (check, t);
    t.app.reset();
    t.folder.deleteRecursively();
    media.reset();
    return true;
}
