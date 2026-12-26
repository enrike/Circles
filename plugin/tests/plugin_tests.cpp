// Clinamen — plugin tests: the real processor and editor, inside a JUCE app with a message loop, without an audio device.
// Usage: clinamen_plugin_tests [folder for the screenshots]
// SPDX-License-Identifier: GPL-3.0-or-later
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "field_tests.h"

#include <atomic>
#include <thread>

using namespace juce;

static int failures = 0;
static void check (bool ok, const String& what)
{
    std::cout << (ok ? "  [ok]   " : "  [FAIL] ") << what.toStdString() << std::endl;
    if (! ok) ++failures;
}

static Button* findButton (Component& root, const String& text)
{
    for (auto* c : root.getChildren())
    {
        if (auto* b = dynamic_cast<Button*> (c); b != nullptr && b->getButtonText() == text) return b;
        if (auto* b = findButton (*c, text)) return b;
    }
    return nullptr;
}

/** Counts what the editor asks to repaint. */
struct RepaintCounter : CachedComponentImage
{
    explicit RepaintCounter (int& c) : count (c) {}
    void paint (Graphics&) override {}
    bool invalidateAll() override { ++count; return true; }
    bool invalidate (const Rectangle<int>&) override { ++count; return true; }
    void releaseResources() override {}
    int& count;
};

struct Runner : private Timer
{
    File shots;
    std::function<void()> onDone;
    std::unique_ptr<ClinamenProcessor> proc;
    std::unique_ptr<ClinamenEditor> editor;
    int step = 0, waited = 0, repaints = 0;
    bool fieldsLoaded = false, sessionsLoaded = false;
    std::thread host;
    std::atomic<bool> hostDone { false };
    std::atomic<int> hostBad { 0 };

    static float render (ClinamenProcessor& p, int blocks, int size = 512, int channels = 2, float input = 0.0f, bool bypass = false)
    {
        AudioBuffer<float> buf (channels, size);
        MidiBuffer midi;
        float peak = 0;
        for (int b = 0; b < blocks; ++b)
        {
            for (int c = 0; c < channels; ++c) FloatVectorOperations::fill (buf.getWritePointer (c), input, size);
            if (bypass) p.processBlockBypassed (buf, midi); else p.processBlock (buf, midi);
            peak = std::max (peak, buf.getMagnitude (0, 0, size));
        }
        return peak;
    }

    static void setMaster (ClinamenProcessor& p, float db)
    {
        auto* v = p.apvts.getParameter ("masterVolume");
        v->setValueNotifyingHost (v->convertTo0to1 (db));
    }
    static float master (ClinamenProcessor& p) { return p.apvts.getRawParameterValue ("masterVolume")->load(); }

    void start()
    {
        proc = std::make_unique<ClinamenProcessor>();
        proc->prepareToPlay (48000, 512);
        startTimer (20);
    }

    void sound()
    {
        check (proc->getName() == "Clinamen", "the name");
        check (std::abs (Decibels::decibelsToGain (master (*proc)) - 0.8f) < 1e-5f, "the master starts at the web's 0.8");
        const float peak = render (*proc, 40);
        check (peak > 0.05f && peak < 1.0f, "it sounds as soon as it opens, peak " + String (Decibels::gainToDecibels (peak), 1) + " dBFS");
        proc->model.togglePlay();
        render (*proc, 10);
        check (render (*proc, 10, 512, 2, 0.5f) <= 0.0f, "stopped: silence, also with sound at the input");
        check (render (*proc, 10, 512, 2, 0.5f, true) <= 0.0f, "bypassed: silence, the input does not come out");
        proc->model.togglePlay();

        // the host asks for more than it announced
        check (render (*proc, 10, 4096) > 0.05f, "a block bigger than the one announced sounds");

        ClinamenProcessor mono;
        auto layout = mono.getBusesLayout();
        layout.outputBuses.getReference (0) = AudioChannelSet::mono();
        check (mono.setBusesLayout (layout), "a mono output is accepted");
        mono.prepareToPlay (48000, 512);
        for (int k = 0; k < clinamen::MAX_PADS; ++k)      // all of it on the right: lost, if only the left came out
        {
            clinamen::PadChange f;
            f.x = 0.999;
            f.hm = 0.0;
            if (k > 1) f.active = false;
            mono.model.control.setPad (k, f);
        }
        const float m = render (mono, 40, 512, 1), big = render (mono, 10, 4096, 1);
        check (m > 0.02f && big > 0.02f, "with a mono output a pad on the right is heard");
    }

    void state()
    {
        setMaster (*proc, -20.0f);
        MemoryBlock mb;
        proc->getStateInformation (mb);
        ClinamenProcessor other;
        other.setStateInformation (mb.getData(), (int) mb.getSize());
        check (std::abs (master (other) + 20.0f) < 1e-3f, "the state brings the master back (its numbers travel as text)");
        const char junk[] = "this is not a state";
        other.setStateInformation (junk, (int) sizeof (junk));
        other.setStateInformation (junk, 0);
        check (std::abs (master (other) + 20.0f) < 1e-3f, "something that is not a state changes nothing");
        setMaster (*proc, clinamen::MASTER_MIN_DB);
        render (*proc, 60);
        check (render (*proc, 10) <= 0.0f, "the master at its lowest is silence");
        setMaster (*proc, clinamen::MASTER_DEFAULT_DB);
    }

    void timerCallback() override
    {
        switch (step)
        {
            case 0: sound(); state(); fieldTests (check, shots); panelTests (check, shots); sessionTests (check, shots); mediaTests (shots); ++step; return;
            case 1:
            {
                if (! fieldsLoaded) { fieldsLoaded = fieldTestsDone (check); return; }
                if (! sessionsLoaded) { sessionsLoaded = sessionTestsDone (check); return; }
                if (! mediaTestsDone (check))
                {
                    if (++waited > 3000) { check (false, "the media tests go on"); std::_Exit (1); }
                    return;
                }
                waited = 0;
                // the host's thread asks for the state and gives it back while the message thread runs the editor
                editor.reset (static_cast<ClinamenEditor*> (proc->createEditorAndMakeActive()));      // as every host: the processor knows that it is open
                editor->setSize (1280, 990);
                editor->addToDesktop (ComponentPeer::windowHasTitleBar);
                editor->setVisible (true);
                editor->toFront (true);
                host = std::thread ([this]
                {
                    for (int i = 0; i < 40; ++i)
                    {
                        MemoryBlock mb;
                        proc->getStateInformation (mb);
                        if (mb.getSize() < 50) ++hostBad;
                        proc->setStateInformation (mb.getData(), (int) mb.getSize());
                    }
                    hostDone = true;
                });
                ++step; return;
            }
            case 2:
            {
                render (*proc, 1);
                if (! hostDone && ++waited < 1500) return;
                check (hostDone, "40 states from the host's thread, with the editor open: no deadlock");
                if (! hostDone) std::_Exit (1);
                host.join();
                check (hostBad == 0, "and each one was whole");
                waited = 0; ++step; return;
            }
            case 3:
            {
                if (++waited < 30) { render (*proc, 2); return; }
                waited = 0;
                if (shots != File())
                {
                    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
                    auto f = shots.getChildFile ("editor.png");
                    f.deleteFile();
                    FileOutputStream os (f);
                    PNGImageFormat().writeImageToStream (image, os);
                }
                {
                    auto& e = proc->engine;
                    check (std::abs (proc->model.aspect.load() - 960.0 / (990 - 44)) < 1e-9, "the engine knows the shape of the field");
                    const float x = e.status.pads[0].x;
                    render (*proc, 100);
                    check (approximatelyEqual (x, e.status.pads[0].x.load()) && e.status.pads[7].active, "it starts with eight circles, and they are still");
                    proc->model.scrambleVectors();
                    render (*proc, 100);
                    check (e.status.pads[0].active && ! approximatelyEqual (x, e.status.pads[0].x.load()) && ! e.status.pads[9].active, "the circles travel, and the interface can see where");
                }
                auto* play = findButton (*editor, "Stop");
                check (play != nullptr, "the bar shows Stop while it plays");
                if (play != nullptr) play->onClick();
                check (! proc->model.isPlaying() && findButton (*editor, "Play") != nullptr, "a click stops and the button says Play");

                editor->grabKeyboardFocus();
                editor->keyPressed (KeyPress (KeyPress::escapeKey));
                check (editor->hasKeyboardFocus (true), "after Esc the editor still has the keyboard");

                for (int w : { ClinamenEditor::MIN_W - 20, ClinamenEditor::MIN_W, 1000, 1280 })     // 20 less: the text is wider on macOS and Windows (guide §10)
                {
                    editor->setSize (w, 600);
                    bool inside = true;
                    auto& bar = *findButton (*editor, "Play")->getParentComponent();
                    for (auto* c : bar.getChildren())
                        if (c->isVisible()) inside = inside && bar.getLocalBounds().contains (c->getBounds());
                    check (inside && findButton (*editor, "Play")->isVisible(), "the bar fits in " + String (w) + " px");
                }
                {
                    // the circles travel also while it is stopped, as in the web; here they stop too
                    clinamen::PadChange still;
                    still.hm = 0.0;
                    for (int k = 0; k < 8; ++k) proc->model.control.setPad (k, still);
                }
                ++step; return;
            }
            case 4:
            {
                // stopped: wait until the meter has fallen, then nothing may ask for a repaint
                render (*proc, 2);
                if (++waited < 250) return;
                if (waited == 250) { editor->setCachedComponentImage (new RepaintCounter (repaints)); repaints = 0; return; }
                if (waited < 300) return;
                check (repaints == 0, "stopped and with the circles still, the editor repaints nothing in a second (" + String (repaints) + ")");
                proc->model.togglePlay();
                waited = 0; ++step; return;
            }
            case 5:
            {
                render (*proc, 2);
                if (++waited < 30) return;
                check (repaints > 0, "playing, it does");
                editor->setCachedComponentImage (nullptr);
                editor.reset();
                proc.reset();
                stopTimer();
                onDone();
                return;
            }
            default: return;
        }
    }
};

class TestApp : public JUCEApplication
{
public:
    const String getApplicationName() override { return "clinamen_plugin_tests"; }
    const String getApplicationVersion() override { return "1"; }
    void initialise (const String& cmd) override
    {
        if (cmd.trim().isNotEmpty())
        {
            runner.shots = File::getCurrentWorkingDirectory().getChildFile (cmd.trim().unquoted());
            runner.shots.createDirectory();
        }
        runner.onDone = [this]
        {
            std::cout << (failures == 0 ? String ("ALL OK") : String (failures) + " FAILURES").toStdString() << std::endl;
            setApplicationReturnValue (failures == 0 ? 0 : 1);
            quit();
        };
        std::cout << "Clinamen plugin tests" << std::endl;
        runner.start();
    }
    void shutdown() override {}
private:
    Runner runner;
};

START_JUCE_APPLICATION (TestApp)
