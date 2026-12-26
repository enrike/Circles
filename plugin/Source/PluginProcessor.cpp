// Clinamen — AudioProcessor. SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

// Audio input only for the SAMPLING card, to come (never sent to the output). The Standalone opens the sound card's
// inputs; in a plugin the input bus starts disabled and the host enables it when it can feed an instrument.
// The AU (an instrument, aumu) gets no input: auval and most AU hosts expect none. Same as Lauki.
AudioProcessor::BusesProperties ClinamenProcessor::makeBuses()
{
    auto buses = BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true);
    const auto wrapper = PluginHostType::getPluginLoadedAs();
    if (wrapper == AudioProcessor::wrapperType_AudioUnit) return buses;
    return buses.withInput ("Input", AudioChannelSet::stereo(), wrapper == AudioProcessor::wrapperType_Standalone);
}

ClinamenProcessor::ClinamenProcessor()
    : AudioProcessor (makeBuses()),
      apvts (*this, nullptr, "PARAMS", clinamen::createParameterLayout())
{
    pMaster = apvts.getRawParameterValue ("masterVolume");
    if (auto* mm = MessageManager::getInstanceWithoutCreating(); mm != nullptr && mm->isThisTheMessageThread())
        refreshStateCache();
    else
        triggerAsyncUpdate();
    startTimer (100);
}

ClinamenProcessor::~ClinamenProcessor()
{
    destructionLock = ixi::TimedMessageLock::ifNeeded();
    stopTimer();
    cancelPendingUpdate();
}

void ClinamenProcessor::timerCallback()
{
    model.control.update();
    if (++ticks % 10 == 0) refreshStateCache();       // once a second
}

void ClinamenProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    setLatencySamples (clinamen::Engine::latency (sampleRate));
}

bool ClinamenProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    const auto in = layouts.getMainInputChannelSet();
    return (out == AudioChannelSet::stereo() || out == AudioChannelSet::mono())
        && (in.isDisabled() || in == AudioChannelSet::stereo() || in == AudioChannelSet::mono());
}

void ClinamenProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    // the input is never sent to the output
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, n);
    midi.clear();

    clinamen::EngineParams p;
    p.playing = model.playing.load (std::memory_order_relaxed);
    p.plate = clinamen::DEFAULT_PLATE;
    p.aspect = model.aspect.load (std::memory_order_relaxed);
    p.vol = juce::Decibels::decibelsToGain ((double) pMaster->load (std::memory_order_relaxed), (double) clinamen::MASTER_MIN_DB);

    // the output bus says how many channels the host hears: the buffer has max (inputs, outputs) channels, so a
    // mono output with a stereo input still has two (channel 0 is the one heard: it gets the mono downmix)
    const int numOut = jlimit (1, 2, std::min (buffer.getNumChannels(), getTotalNumOutputChannels()));
    float* L = buffer.getWritePointer (0);
    float* R = numOut > 1 ? buffer.getWritePointer (1) : nullptr;
    if (R != nullptr)
        engine.process (L, R, n, p);
    else
        for (int done = 0; done < n;)   // in pieces: any block size, also a bigger one than announced
        {
            const int m = std::min (n - done, clinamen::Engine::QUANTUM);
            engine.process (monoL.data(), monoR.data(), m, p);
            for (int i = 0; i < m; ++i) L[done + i] = 0.5f * (monoL[(size_t) i] + monoR[(size_t) i]);
            done += m;
        }

    const auto keepPeak = [] (std::atomic<float>& peak, float now)
    {
        float was = peak.load (std::memory_order_relaxed);
        while (now > was && ! peak.compare_exchange_weak (was, now, std::memory_order_relaxed)) {}
    };
    keepPeak (peakL, buffer.getMagnitude (0, 0, n));
    keepPeak (peakR, buffer.getMagnitude (numOut > 1 ? 1 : 0, 0, n));
}

void ClinamenProcessor::processBlockBypassed (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    // JUCE's default leaves the input channels in the buffer: with an input bus, a bypass would pass the input
    // to the output. Clinamen is an instrument: bypassed, it is silent.
    buffer.clear();
    midi.clear();
}

// ---------------------------------------------------------------- state (ixi-juce-guide §6, TimedMessageLock.h)
void ClinamenProcessor::writeState (MemoryBlock& destData)
{
    ValueTree root ("CLINAMENSTATE");
    root.setProperty ("version", 1, nullptr);
    root.appendChild (apvts.copyState(), nullptr);
    root.appendChild (model.toValueTree(), nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary (*xml, destData);
}

void ClinamenProcessor::readState (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto root = ValueTree::fromXml (*xml);
    if (! root.hasType ("CLINAMENSTATE")) return;
    auto params = root.getChildWithName (apvts.state.getType());
    if (params.isValid()) apvts.replaceState (params);
    auto m = root.getChildWithName ("MODEL");
    if (m.isValid()) model.fromValueTree (m);
}

void ClinamenProcessor::refreshStateCache()
{
    MemoryBlock mb;
    writeState (mb);
    const ScopedLock sl (stateCacheLock);
    stateCache = std::move (mb);
}

void ClinamenProcessor::getStateInformation (MemoryBlock& destData)
{
    const auto mm = ixi::TimedMessageLock::ifNeeded();
    if (mm == nullptr || mm->isLocked())
    {
        {
            const ScopedLock sl (stateCacheLock);
            if (hasPendingState) { destData = pendingState; return; }
        }
        writeState (destData);
        return;
    }
    const ScopedLock sl (stateCacheLock);
    destData = hasPendingState ? pendingState : stateCache;
}

void ClinamenProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto mm = ixi::TimedMessageLock::ifNeeded();
    if (mm == nullptr || mm->isLocked())
    {
        { const ScopedLock sl (stateCacheLock); hasPendingState = false; pendingState.reset(); }
        readState (data, sizeInBytes);
        refreshStateCache();
        return;
    }
    { const ScopedLock sl (stateCacheLock); pendingState.replaceAll (data, (size_t) sizeInBytes); hasPendingState = true; }
    triggerAsyncUpdate();
}

void ClinamenProcessor::handleAsyncUpdate()
{
    MemoryBlock mb;
    {
        const ScopedLock sl (stateCacheLock);
        if (hasPendingState) { mb = std::move (pendingState); pendingState.reset(); hasPendingState = false; }
    }
    if (mb.getSize() > 0) readState (mb.getData(), (int) mb.getSize());
    refreshStateCache();
}

AudioProcessorEditor* ClinamenProcessor::createEditor() { return new ClinamenEditor (*this); }

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ClinamenProcessor(); }
