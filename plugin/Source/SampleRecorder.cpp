// Clinamen — the recorder of the SAMPLING card. SPDX-License-Identifier: GPL-3.0-or-later
#include "SampleRecorder.h"

namespace clinamen
{
using namespace juce;
static constexpr auto relaxed = std::memory_order_relaxed;

SampleRecorder::SampleRecorder()
{
    for (int i = 0; i < NUM_REC_SOURCES; ++i) gainDb[i] = REC_GAIN_DEFAULTS[i];
}

void SampleRecorder::prepare (double rate, int maxBlock)
{
    sampleRate = rate > 0 ? rate : 44100.0;
    const int size = std::max (maxBlock, 8192);
    in.setSize (2, size, false, true, false);
    mix.setSize (2, size, false, true, false);
    before.setSize (2, std::max (64, (int) std::ceil (sampleRate.load() * 0.01)), false, true, false);
    beforePos = beforeLength = inFrames = 0;
    lastGain = -1.0f;
}

bool SampleRecorder::isStereo (RecSource s) const
{
    return s == RecSource::Output || s == RecSource::InputPlusOutput || (s == RecSource::Input12 && inputs.load() != 1);
}

void SampleRecorder::captureInput (const AudioBuffer<float>& buffer, int numInputs, int n)
{
    numInputs = jlimit (0, 2, std::min (numInputs, buffer.getNumChannels()));
    inputs.store (numInputs, relaxed);
    inFrames = numInputs > 0 ? std::min (n, in.getNumSamples()) : 0;
    for (int ch = 0; ch < numInputs && inFrames > 0; ++ch) in.copyFrom (ch, 0, buffer, ch, 0, inFrames);
}

void SampleRecorder::process (const float* outL, const float* outR, int n)
{
    if (outR == nullptr) outR = outL;
    const int size = mix.getNumSamples();
    if (size <= 0 || n <= 0) return;                          // before prepare(): the loop below would never end
    const int numInputs = inputs.load (relaxed);
    const bool idle = state.load (std::memory_order_acquire) == (int) State::Idle;
    const auto src = (RecSource) (idle ? source : recordedSource).load (relaxed);
    const bool stereo = idle ? isStereo (src) : channels.load (relaxed) == 2;
    const float* in1 = in.getReadPointer (0);
    const float* in2 = in.getReadPointer (numInputs >= 2 ? 1 : 0);

    // a change of the gain goes over the block, without a click; another source starts at its own
    const float gain = Decibels::decibelsToGain (gainDb[(int) src].load (relaxed));
    if (lastGain < 0 || lastSource != (int) src) lastGain = gain;
    lastSource = (int) src;
    const float step = (gain - lastGain) / (float) n;
    float g = lastGain;
    lastGain = gain;

    for (int from = 0; from < n; from += size)
    {
        const int m = std::min (size, n - from);
        float* l = mix.getWritePointer (0);
        float* r = mix.getWritePointer (1);
        for (int i = 0; i < m; ++i)
        {
            const int k = from + i;
            const bool has = numInputs > 0 && k < inFrames;
            const float a = has ? in1[k] : 0.0f, b = has ? in2[k] : 0.0f;
            switch (src)
            {
                case RecSource::Input1:          l[i] = r[i] = a; break;
                case RecSource::Input2:          l[i] = r[i] = numInputs >= 2 ? b : 0.0f; break;
                case RecSource::Input12:         l[i] = a; r[i] = b; break;
                case RecSource::Output:          l[i] = outL[k]; r[i] = outR[k]; break;
                case RecSource::InputPlusOutput: l[i] = a + outL[k]; r[i] = b + outR[k]; break;
            }
            g += step;
            l[i] *= g;
            r[i] *= g;
        }
        const float loudL = mix.getMagnitude (0, 0, m), loudR = stereo ? mix.getMagnitude (1, 0, m) : loudL;
        if (loudL > peakL.load (relaxed)) peakL.store (loudL, relaxed);
        if (loudR > peakR.load (relaxed)) peakR.store (loudR, relaxed);

        const int now = state.load (std::memory_order_acquire);
        if (now == (int) State::Recording)
        {
            const float* all[] = { l, r };
            write (all, m);
        }
        else if (now == (int) State::Waiting)
        {
            if (const auto r0 = run.load (relaxed); r0 != seenRun) { seenRun = r0; beforePos = beforeLength = 0; }
            const float level = Decibels::decibelsToGain (startAtDb.load (relaxed));
            const int kept = before.getNumSamples();
            int at = 0;
            for (; at < m && std::max (std::abs (l[at]), stereo ? std::abs (r[at]) : 0.0f) < level; ++at)
            {
                before.setSample (0, beforePos, l[at]);
                before.setSample (1, beforePos, r[at]);
                beforePos = (beforePos + 1) % kept;
                beforeLength = std::min (kept, beforeLength + 1);
            }
            if (at == m) continue;
            // what came before, the oldest first, and the block from there on
            const int first = beforeLength < kept ? 0 : beforePos;
            const float* old[] = { before.getReadPointer (0, first), before.getReadPointer (1, first) };
            write (old, beforeLength < kept ? beforeLength : kept - beforePos);
            const float* rest[] = { before.getReadPointer (0), before.getReadPointer (1) };
            if (beforeLength == kept) write (rest, beforePos);
            const float* fresh[] = { l + at, r + at };
            write (fresh, m - at);
            // only if nobody has stopped it meanwhile: a plain store would leave it recording for ever, without a file
            int waiting = (int) State::Waiting;
            state.compare_exchange_strong (waiting, (int) State::Recording);
        }
    }
}

void SampleRecorder::write (const float* const* from, int n)
{
    const auto left = (int64) (REC_MAX_SECONDS * sampleRate.load (relaxed)) - file.frames();
    file.write (from, (int) std::min<int64> (n, left));
    if (left <= n) full.store (true, relaxed);
}

bool SampleRecorder::start (const File& target, String& error)
{
    stop();
    const auto src = (RecSource) source.load();
    const int count = isStereo (src) ? 2 : 1;
    if (! file.open (target, sampleRate.load(), count, 32, error)) return false;       // floating point: over 0 dBFS nothing is cut
    full = false;
    recordedSource = (int) src;
    channels = count;
    ++run;
    state.store ((int) (startAtDb.load() > REC_START_OFF ? State::Waiting : State::Recording), std::memory_order_release);
    return true;
}

File SampleRecorder::stop()
{
    state.store ((int) State::Idle, std::memory_order_release);
    return file.close();
}

} // namespace clinamen
