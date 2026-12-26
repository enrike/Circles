// Clinamen — the recorder of the SAMPLING card: an audio input, Clinamen's own output or both, into a WAV file that becomes a sample of the library.
// From SpinDrum 53d59bd (and Lauki). The audio thread only copies into buffers that are already there. SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "WavFile.h"

namespace clinamen
{

enum class RecSource { Input1, Input2, Input12, Output, InputPlusOutput };
constexpr int NUM_REC_SOURCES = 5;
inline constexpr const char* REC_SOURCE_NAMES[NUM_REC_SOURCES] = { "Input 1", "Input 2", "Input 1+2 (stereo)", "Clinamen output", "Input + Clinamen output" };
inline constexpr const char* REC_SOURCE_IDS[NUM_REC_SOURCES] = { "in1", "in2", "in12", "out", "inout" };

constexpr float REC_START_OFF = -61.0f;                       // the lowest of Start at: it records at once
constexpr float REC_GAIN_MIN = -24.0f, REC_GAIN_MAX = 24.0f;  // dB
/** One gain per source (guide §6). A pad plays its sample about 12 dB lower (pan, headroom, volumes): the output is recorded louder by as much, so that it comes back as loud as it was. */
inline constexpr float REC_GAIN_DEFAULTS[NUM_REC_SOURCES] = { 0.0f, 0.0f, 0.0f, 12.4f, 12.4f };
constexpr double REC_MAX_SECONDS = 60.0;

class SampleRecorder
{
public:
    enum class State { Idle, Waiting, Recording };

    SampleRecorder();

    // ---- audio thread ----
    void prepare (double sampleRate, int maxBlock);
    /** Before the output goes into the same buffer: keeps the inputs. */
    void captureInput (const juce::AudioBuffer<float>&, int numInputs, int n);
    /** After the master: makes the chosen source, measures it, and writes it while it records. outR: nullptr with a mono output. */
    void process (const float* outL, const float* outR, int n);

    // ---- message thread ----
    /** It waits when Start at is not off. */
    bool start (const juce::File&, juce::String& error);
    /** The file, or none when nothing was recorded. */
    juce::File stop();
    State getState() const        { return (State) state.load(); }
    bool isActive() const         { return getState() != State::Idle; }
    bool hasReachedLimit() const  { return full.load(); }
    double seconds() const        { return (double) file.frames() / sampleRate.load(); }
    /** The loudest since the last call. */
    void takePeaks (float& l, float& r) { l = peakL.exchange (0.0f); r = peakR.exchange (0.0f); }
    int numInputs() const         { return inputs.load(); }
    bool isStereo (RecSource) const;

    std::atomic<int> source { (int) RecSource::Output };      // the web's
    std::atomic<float> startAtDb { REC_START_OFF };
    std::atomic<float> gainDb[NUM_REC_SOURCES];               // before the meter and Start at: what they show is what is recorded

private:
    void write (const float* const* channels, int n);

    juce::AudioBuffer<float> in, mix, before;                 // before: the last 10 ms while it waits, so that the attack is not cut
    int beforePos = 0, beforeLength = 0, inFrames = 0;
    std::atomic<double> sampleRate { 44100.0 };
    std::atomic<int> inputs { 0 }, state { (int) State::Idle }, recordedSource { 0 }, channels { 2 };
    std::atomic<juce::uint32> run { 0 };                      // +1 with every start: the audio thread empties `before` by itself
    juce::uint32 seenRun = 0;
    float lastGain = -1.0f;                                   // below 0: the next one is taken at once
    int lastSource = -1;
    std::atomic<float> peakL { 0.0f }, peakR { 0.0f };
    std::atomic<bool> full { false };
    WavFile file;

    JUCE_DECLARE_NON_COPYABLE (SampleRecorder)
};

} // namespace clinamen
