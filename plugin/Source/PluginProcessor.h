// Clinamen — AudioProcessor: parameters, the engine, the model and the plugin state.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>

#include "dsp/Engine.h"
#include "Model.h"
#include "ixi/snippets/TimedMessageLock.h"

class ClinamenProcessor : public juce::AudioProcessor,
                          private juce::AsyncUpdater,
                          private juce::Timer
{
public:
    ClinamenProcessor();
    ~ClinamenProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;   // silence
    using AudioProcessor::processBlockBypassed;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Clinamen"; }
    bool acceptsMidi() const override { return true; }     // not used yet: kept so hosts see an instrument
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Declared first so that it is released after every other member (see TimedMessageLock.h)
    std::unique_ptr<ixi::TimedMessageLock> destructionLock;

    juce::AudioProcessorValueTreeState apvts;
    clinamen::Engine engine;
    clinamen::Model model { engine, apvts };

    /** The loudest of each output channel since the last call, for the meter. */
    void takePeaks (float& l, float& r) { l = peakL.exchange (0.0f); r = peakR.exchange (0.0f); }

    // ---- Rec WAV: the master output, 24-bit stereo (a mono one goes to both channels) ----
    bool startRecording (juce::String& error);
    /** The file, or none when nothing was recorded. */
    juce::File stopRecording()       { return recording.close(); }
    bool isRecording() const         { return recording.isOpen(); }
    const juce::File& recordingFile() const { return recording.getFile(); }
    double recordingSeconds() const  { return (double) recording.frames() / recordingRate; }
    juce::File recordDir;                             // empty: Music/Clinamen (the tests use another)

    /** The size of the window, for the next time that it opens; empty until it has been open once. The shape of the field is heard (docs/DECISIONS.md). */
    juce::Point<int> editorSize;

private:
    static BusesProperties makeBuses();

    void writeState (juce::MemoryBlock&);
    void readState (const void* data, int size);
    void refreshStateCache();
    void handleAsyncUpdate() override;
    void timerCallback() override;
    int ticks = 0;
    juce::CriticalSection stateCacheLock;
    juce::MemoryBlock stateCache, pendingState;
    bool hasPendingState = false;
    juce::uint32 stateCounter = 0;                    // one more with every state that is given: another may come while one is applied
    void forgetPendingState (juce::uint32 applied);   // only after refreshStateCache()

    std::atomic<float>* pMaster = nullptr;
    clinamen::WavFile recording;
    std::atomic<double> preparedRate { 44100.0 };
    double recordingRate = 44100.0;                   // of the file that is open. Message thread
    std::array<float, clinamen::Engine::QUANTUM> monoL {}, monoR {};
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ClinamenProcessor)
};
