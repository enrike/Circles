// Clinamen — a WAV file written from the audio thread: it only copies into a buffer, and another thread writes to the disk.
// For SAMPLING (SampleRecorder.h) and Rec WAV (PluginProcessor). From SpinDrum 53d59bd, where each one had its own copy of this.
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>

namespace clinamen
{

class WavFile
{
public:
    WavFile()  { thread.startThread(); }
    ~WavFile() { close(); thread.stopThread (2000); }

    // ---- message thread ----
    /** bits: 24, or 32 for floating point. The folder is made when it is not there. */
    bool open (const juce::File& target, double sampleRate, int channels, int bits, juce::String& error)
    {
        close();
        if (! target.getParentDirectory().createDirectory()) { error = "Cannot create " + target.getParentDirectory().getFullPathName(); return false; }
        auto disk = std::make_unique<juce::FileOutputStream> (target);
        if (disk->failedToOpen()) { error = "Cannot write " + target.getFullPathName(); return false; }
        std::unique_ptr<juce::OutputStream> stream = std::move (disk);
        using Options = juce::AudioFormatWriterOptions;
        auto made = juce::WavAudioFormat().createWriterFor (stream, Options {}.withSampleRate (sampleRate).withNumChannels (channels).withBitsPerSample (bits)
                                                                        .withSampleFormat (bits == 32 ? Options::SampleFormat::floatingPoint : Options::SampleFormat::integral));
        if (made == nullptr) { error = "Cannot create the WAV writer"; return false; }
        auto threaded = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (made.release(), thread, 65536);
        file = target;
        written = 0;
        const juce::SpinLock::ScopedLockType sl (lock);
        writer = std::move (threaded);
        opened = true;
        return true;
    }

    /** The file, whole; or none, and it is deleted, when nothing got to it. (Its size would not say it: the header alone takes about 100 bytes.) */
    juce::File close()
    {
        opened = false;
        std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> last;
        {
            const juce::SpinLock::ScopedLockType sl (lock);
            last = std::move (writer);
        }
        if (last == nullptr) return {};
        last.reset();                                         // writes what is left
        const auto done = std::exchange (file, juce::File());
        if (written.load() >= 2) return done;
        done.deleteFile();
        return {};
    }

    bool isOpen() const           { return opened.load (std::memory_order_relaxed); }
    const juce::File& getFile() const { return file; }
    // ---- any thread ----
    juce::int64 frames() const    { return written.load (std::memory_order_relaxed); }

    // ---- audio thread ----
    /** Never waits: what does not fit is lost, and not counted. */
    void write (const float* const* channels, int n)
    {
        if (n <= 0) return;
        const juce::SpinLock::ScopedTryLockType sl (lock);
        if (sl.isLocked() && writer != nullptr && writer->write (channels, n)) written.fetch_add (n, std::memory_order_relaxed);
    }

private:
    juce::TimeSliceThread thread { "Clinamen WAV" };
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> writer;
    juce::SpinLock lock;
    juce::File file;
    std::atomic<juce::int64> written { 0 };
    std::atomic<bool> opened { false };

    JUCE_DECLARE_NON_COPYABLE (WavFile)
};

} // namespace clinamen
