// Clinamen — model (message thread): what the app has, with or without an editor. For now, Play and some pads with the built-in sounds.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>

#include "dsp/BuiltInSounds.h"
#include "dsp/EngineControl.h"

namespace clinamen
{

constexpr float MASTER_MIN_DB = -60.0f;                       // and below: silence
constexpr float MASTER_DEFAULT_DB = -1.9382003f;              // the web's 0.8

constexpr Plate::Settings DEFAULT_PLATE { 0.5, 0.5, 0.5, 0.5 };       // Amount, Size, Ring, Damp: the web's app. Its card comes in stage 3

inline juce::String formatDb (float db)
{
    return db <= MASTER_MIN_DB ? juce::String::fromUTF8 ("-\xe2\x88\x9e dB") : (db > 0 ? "+" : "") + juce::String (db, 1) + " dB";
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "masterVolume", 1 }, "Master Volume",
                                                       NormalisableRange<float> (MASTER_MIN_DB, 6.0f), MASTER_DEFAULT_DB,
                                                       AudioParameterFloatAttributes().withLabel ("dB")
                                                           .withStringFromValueFunction ([] (float v, int) { return String (v, 1); })));
    return layout;
}

class Model
{
public:
    /** Read by the audio thread. The app opens playing, as the others: a plugin that opened stopped would be silent in its song. */
    std::atomic<bool> playing { true };
    bool isPlaying() const { return playing.load(); }
    void togglePlay() { playing = ! playing.load(); }

    /** Read by the audio thread: the shape of the field, which gives the distances. The last one stays with the editor closed, as in the web. */
    std::atomic<double> aspect { 4.0 / 3.0 };

    const Status& status;                        // where the pads are now
    EngineControl control;                       // the pads and the samples go to the engine through it
    explicit Model (Engine& e) : status (e.status), control (e) { startScene(); }

    /** Until there is an interface (stage 3): eight pads on their way across the field, with the six sources, to hear them, and their
        squares spread over the plate. The notes, the web's: A minor pentatonic. */
    void startScene()
    {
        std::vector<int> ids;
        for (auto& s : makeBuiltInSounds()) ids.push_back (control.addSample (std::move (s.sample)));
        for (int k = 0; k < 8; ++k)
        {
            PadChange f;
            f.active = true;
            f.x = 0.5 + (k % 4 - 1.5) * 0.12;
            f.y = 0.5 + (k / 4 - 0.5) * 0.2;
            f.hx = 0.1 + 0.8 * ((k * 3) % 8) / 7.0;
            f.hy = 0.1 + 0.8 * ((k * 5) % 8) / 7.0;
            f.ha = 0.6 + 2.4 * k;
            f.hm = 12.0 + 5.0 * k;
            f.sample = ids[(size_t) k % ids.size()];
            f.src = (Source) (k % NUM_SOURCES);
            constexpr double NOTES[] = { 45, 52, 57, 60, 64, 67, 69, 72 };
            f.note = NOTES[k];
            f.vol = 0.8511380382;                      // -1.4 dB, the web's default
            control.setPad (k, f);
        }
    }

    juce::ValueTree toValueTree() const { return juce::ValueTree ("MODEL"); }   // pads and settings: stage 4
    void fromValueTree (const juce::ValueTree&) {}
};

} // namespace clinamen
