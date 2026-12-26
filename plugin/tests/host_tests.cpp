// Clinamen — test host (from the ixi template): loads the built VST3 and LV2 binaries and exercises them like a DAW would:
// configuration changes, parameters, the state, the editor in a real window.
// Usage: clinamen_host_tests <plugin name> <path/Clinamen.vst3> <path/Clinamen.lv2>
// SPDX-License-Identifier: GPL-3.0-or-later
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <cctype>
#include <string>

using namespace juce;

static int failures = 0;
static void check (bool ok, const String& what)
{
    std::cout << (ok ? "  [ok]   " : "  [FAIL] ") << what.toStdString() << std::endl;
    if (! ok) ++failures;
}

// The plugin's state with only the master volume, and a session if there is one (same format as its getStateInformation)
static MemoryBlock makeState (double masterDb, const String& session = {})
{
    ValueTree root ("CLINAMENSTATE"), params ("PARAMS"), p ("PARAM");
    p.setProperty ("id", "masterVolume", nullptr);
    p.setProperty ("value", masterDb, nullptr);
    params.appendChild (p, nullptr);
    root.appendChild (params, nullptr);
    if (session.isNotEmpty())
    {
        ValueTree model ("MODEL");
        model.setProperty ("session", session, nullptr);
        root.appendChild (model, nullptr);
    }
    MemoryBlock mb;
    AudioProcessor::copyXmlToBinary (*root.createXml(), mb);
    return mb;
}

// The host wraps the plugin blob (copyXmlToBinary: "VC2!"...) in JUCE base64 ("size.data"),
// inside XML (VST3) or Turtle (LV2). Replaces that blob with another one, keeping whatever follows it.
static String replaceBlobInText (const String& juceText, const MemoryBlock& newBlob, MemoryBlock* found = nullptr)
{
    // std::string: juce::String is UTF-8, so operator[] and length() walk from the start (O(n²) on big states)
    const std::string text = juceText.toStdString();
    const size_t p = text.find ("VMjLg");                 // "VC2!" in JUCE base64
    if (p == std::string::npos || p == 0 || text[p - 1] != '.') return {};
    size_t a = p - 1;
    while (a > 0 && std::isdigit ((unsigned char) text[a - 1])) --a;
    const size_t b = text.find_first_not_of (".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+", p);
    const size_t end = b == std::string::npos ? text.size() : b;
    MemoryBlock old;
    if (! old.fromBase64Encoding (String (text.substr (a, end - a)))) return {};
    const auto* d = static_cast<const uint8*> (old.getData());
    const size_t oldLen = 8 + (size_t) ByteOrder::littleEndianInt (d + 4);
    if (found != nullptr) *found = old;
    MemoryBlock repl (newBlob);
    if (old.getSize() > oldLen) repl.append (d + oldLen, old.getSize() - oldLen);   // the wrapper's private data
    return String (text.substr (0, a)) + repl.toBase64Encoding() + String (text.substr (end));
}

static MemoryBlock injectState (const MemoryBlock& hosted, const MemoryBlock& newBlob)
{
    if (auto xml = AudioProcessor::getXmlFromBinary (hosted.getData(), (int) hosted.getSize()))
    {
        for (auto* e : xml->getChildIterator())
        {
            const String r = replaceBlobInText (e->getAllSubText(), newBlob);
            if (r.isEmpty()) continue;
            e->deleteAllTextElements();
            e->addTextElement (r);
            MemoryBlock out;
            AudioProcessor::copyXmlToBinary (*xml, out);
            return out;
        }
        return {};
    }
    const String r = replaceBlobInText (hosted.toString(), newBlob);
    if (r.isEmpty()) return {};
    MemoryBlock out (r.toRawUTF8(), r.getNumBytesAsUTF8());
    return out;
}

/** The session inside what the host keeps of the plugin. */
static var sessionIn (const MemoryBlock& hosted)
{
    MemoryBlock blob;
    if (auto xml = AudioProcessor::getXmlFromBinary (hosted.getData(), (int) hosted.getSize()))
    {
        for (auto* e : xml->getChildIterator())
            if (blob.isEmpty()) replaceBlobInText (e->getAllSubText(), {}, &blob);
    }
    else replaceBlobInText (hosted.toString(), {}, &blob);
    if (auto xml = AudioProcessor::getXmlFromBinary (blob.getData(), (int) blob.getSize()))
        return JSON::parse (ValueTree::fromXml (*xml).getChildWithName ("MODEL")["session"].toString());
    return {};
}

struct Runner : private Timer
{
    AudioPluginFormatManager formats;
    StringArray paths;
    int current = -1, step = 0, waited = 0;
    std::unique_ptr<AudioPluginInstance> inst;
    std::unique_ptr<DocumentWindow> window;
    String name;
    std::function<void()> onDone;

    /** RMS of `blocks` blocks, with a constant sound in every channel of the buffer when they go in. */
    float run (int blocks, int bs, bool* finite = nullptr)
    {
        AudioBuffer<float> buf (std::max (2, std::max (inst->getTotalNumInputChannels(), inst->getTotalNumOutputChannels())), bs);
        double sum = 0; int n = 0;
        for (int b = 0; b < blocks; ++b)
        {
            MidiBuffer midi;
            for (int ch = 0; ch < buf.getNumChannels(); ++ch) FloatVectorOperations::fill (buf.getWritePointer (ch), 0.25f, bs);
            inst->processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < bs; ++i)
                {
                    const float v = buf.getSample (ch, i);
                    if (finite != nullptr && ! std::isfinite (v)) *finite = false;
                    sum += v * v; ++n;
                }
        }
        return (float) std::sqrt (sum / std::max (1, n));
    }

    PluginDescription description;
    MemoryBlock saved;                              // a project that is closed and opened again
    var savedSession;

    bool inject (double masterDb, const String& session = {})
    {
        MemoryBlock hosted;
        inst->getStateInformation (hosted);
        const auto st = injectState (hosted, makeState (masterDb, session));
        if (st.getSize() == 0) return false;
        inst->setStateInformation (st.getData(), (int) st.getSize());
        return true;
    }

    void start()
    {
        addDefaultFormatsToManager (formats);
        next();
    }

    void next()
    {
        inst.reset();
        if (++current >= paths.size()) { stopTimer(); if (onDone) onDone(); return; }
        step = 0;
        std::cout << "== " << paths[current].toStdString() << std::endl;
        OwnedArray<PluginDescription> types;
        for (auto* f : formats.getFormats())
        {
            if (! f->fileMightContainThisPluginType (paths[current])) continue;
            f->findAllTypesForFile (types, paths[current]);
            if (! types.isEmpty()) break;
        }
        check (types.size() == 1, "the binary contains one plugin");
        if (types.isEmpty()) { next(); return; }
        const auto& d = *types[0];
        description = d;
        // JUCE's LV2 host only infers the plugin class when the LV2 core spec is installed (not on
        // Windows/macOS runners), so for LV2 the bundle's own declaration also counts.
        const bool instrument = d.isInstrument
            || (d.pluginFormatName == "LV2"
                && File (paths[current]).getChildFile ("dsp.ttl").loadFileAsString().contains ("InstrumentPlugin"));
        check (d.name == name && instrument, "name '" + d.name + "', instrument (" + d.pluginFormatName + ")");
        String err;
        inst = formats.createPluginInstance (d, 48000, 512, err);
        check (inst != nullptr, "instance created " + err);
        if (inst == nullptr) { next(); return; }
        startTimer (20);
    }

    void timerCallback() override
    {
        switch (step)
        {
            case 0:
            {
                check (inst->acceptsMidi(), "accepts MIDI");
                check (inst->getTotalNumOutputChannels() == 2, "stereo output");
                bool found = false;
                for (auto* p : inst->getParameters()) found = found || p->getName (100) == "Master Volume";
                check (found, "Master Volume is a parameter of the host");
                bool finite = true;
                float quietest = 1.0f;
                bool late = true;
                for (double sr : { 44100.0, 96000.0, 48000.0 })
                    for (int bs : { 1, 64, 1023, 512 })
                    {
                        inst->releaseResources();   // like a DAW changing the configuration
                        inst->setRateAndBufferSizeDetails (sr, bs);
                        inst->prepareToPlay (sr, bs);
                        run ((int) sr / bs, bs, &finite);        // the circles take 0.8 s to grow; an LV2 host makes the plugin again at each rate
                        late = late && inst->getLatencySamples() == roundToInt (0.003 * sr) - 1;      // LV2: told with the first block
                        quietest = std::min (quietest, run ((int) sr / 10 / bs, bs, &finite));
                    }
                check (late, "the host knows the 3 ms of the limiter at each rate (" + String (inst->getLatencySamples()) + " samples at 48 kHz)");
                check (finite && quietest > 0.01f, "it sounds, without NaN, at 44.1/96/48 kHz and blocks 1/64/1023/512 (rms " + String (quietest, 3) + ")");
                for (auto* p : inst->getParameters()) { p->setValueNotifyingHost (1.0f); p->setValueNotifyingHost (p->getDefaultValue()); }
                run (2, 512);   // JUCE's LV2 host sends those changes with the next block: after the state, they would undo it
                check (inject (-60.0), "host-wrapped state located (" + inst->getPluginDescription().pluginFormatName + ")");
                waited = 0;
                ++step; return;
            }
            case 1:
            {
                const float r = run (20, 512);         // applied on the message thread: a moment later
                if (r > 0.0f && ++waited < 100) return;
                check (r <= 0.0f, "a state with the master at its lowest -> silence");
                inject (0.0);
                waited = 0;
                ++step; return;
            }
            case 2:
            {
                const float r = run (20, 512);
                if (r < 0.02f && ++waited < 100) return;
                check (r > 0.02f, "a state at 0 dB -> it sounds (rms " + String (r, 3) + ")");
                MemoryBlock own;
                inst->getStateInformation (own);
                inst->setStateInformation (own.getData(), (int) own.getSize());
                waited = 0;
                ++step; return;
            }
            case 3:
            {
                if (++waited < 25) { run (4, 512); return; }   // its pads come again, and their circles grow
                waited = 0;
                check (run (20, 512) > 0.02f, "its own state back: it goes on sounding");
                inject (0.0, R"({ "app": "Clinamen", "schema": 2, "samples": [{ "name": "gone.wav", "path": "/nowhere/gone.wav" }], "pads": [
                    { "source": "klang", "partials": 5, "hx": 0.25, "hy": 0.5, "ha": 1, "hm": 40, "x": 0.3, "y": 0.6 },
                    { "source": "sample", "sample": "gone.wav", "trim": [0.25, 0.5], "hx": 0.75, "hy": 0.5, "hm": 0, "x": 0.4, "y": 0.7 },
                    { "source": "lines", "volDb": -9, "hx": 0.5, "hy": 0.5, "hm": 0, "x": 0.45, "y": 0.5 } ] })");
                ++step; return;
            }
            case 4:
            {
                if (++waited < 20) { run (4, 512); return; }   // the first circle travels
                waited = 0;
                inst->getStateInformation (saved);
                savedSession = sessionIn (saved);
                const var pads = savedSession["pads"];
                check (pads.size() == 3 && pads[0]["source"].toString() == "klang" && pads[1]["sample"].toString() == "gone.wav" && std::abs ((double) pads[2]["volDb"] + 9) < 1e-6, "a session in the state: its pads, also the one whose sample is missing");
                check (std::abs ((double) pads[0]["y"] - 0.6) > 0.005 && std::abs ((double) pads[2]["y"] - 0.5) < 1e-4, "and where the circles are now");
                String err;                                    // the project is closed and opened again
                inst.reset();
                inst = formats.createPluginInstance (description, 48000, 512, err);
                if (inst == nullptr) { check (false, "opened again " + err); stopTimer(); next(); return; }
                inst->setStateInformation (saved.getData(), (int) saved.getSize());
                inst->prepareToPlay (48000, 512);
                ++step; return;
            }
            case 5:
            {
                if (++waited < 10) return;                     // without audio: nothing moves
                waited = 0;
                MemoryBlock again;
                inst->getStateInformation (again);
                const var session = sessionIn (again);
                check (session["pads"].size() == 3 && JSON::toString (session, true) == JSON::toString (savedSession, true), "the project closed and opened again: the same session, letter by letter");
                ++step; return;
            }
            case 6:
            {
                // Editor in a real window
                auto* ed = inst->createEditorAndMakeActive();
                check (ed != nullptr, "editor created");
                if (ed != nullptr)
                {
                    window = std::make_unique<DocumentWindow> ("host", Colours::black, 0);
                    window->setContentNonOwned (ed, true);
                    window->setVisible (true);
                    check (ed->getWidth() >= 820 && ed->getHeight() >= 560, "editor size " + String (ed->getWidth()) + "x" + String (ed->getHeight()));
                }
                ++step; return;
            }
            case 7:
            {
                if (++waited < 25) { run (1, 512); return; }  // ~0.5 s with the editor open and audio
                waited = 0;
                if (window != nullptr)
                {
                    auto* ed = dynamic_cast<AudioProcessorEditor*> (window->getContentComponent());
                    window->clearContentComponent();
                    window.reset();
                    delete ed;
                }
                check (true, "editor closed");
                inst->releaseResources();
                stopTimer();
                next();
                return;
            }
            default: return;
        }
    }
};

class HostApp : public JUCEApplication
{
public:
    const String getApplicationName() override { return "clinamen_host_tests"; }
    const String getApplicationVersion() override { return "1"; }
    void initialise (const String&) override
    {
        const auto args = getCommandLineParameterArray();
        runner.name = args[0].unquoted();
        for (auto& a : StringArray (args.begin() + 1, args.size() - 1))   // absolute: JUCE's LV2 host needs a full bundle path
            runner.paths.add (File::getCurrentWorkingDirectory().getChildFile (a).getFullPathName());
        runner.onDone = [this]
        {
            std::cout << (failures == 0 ? String ("ALL OK") : String (failures) + " FAILURES").toStdString() << std::endl;
            setApplicationReturnValue (failures == 0 ? 0 : 1);
            quit();
        };
        runner.start();
    }
    void shutdown() override {}
private:
    Runner runner;
};

START_JUCE_APPLICATION (HostApp)
