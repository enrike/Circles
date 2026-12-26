// Clinamen — model (message thread): what the app has, with or without an editor. For now, Play and one sound.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <JuceHeader.h>

#include "dsp/BuiltInSounds.h"

namespace clinamen
{

constexpr float MASTER_MIN_DB = -60.0f;                       // and below: silence
constexpr float MASTER_DEFAULT_DB = -1.9382003f;              // the web's 0.8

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

    const SampleData sound = makeDrone();   // the engine reads it: it does not change while the plugin lives

    juce::ValueTree toValueTree() const { return juce::ValueTree ("MODEL"); }   // pads and settings: stage 4
    void fromValueTree (const juce::ValueTree&) {}
};

} // namespace clinamen
