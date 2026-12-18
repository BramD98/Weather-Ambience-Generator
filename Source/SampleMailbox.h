/*
  ==============================================================================

    SampleMailbox.h
    Created: 18 Dec 2026 2:47:58pm
    Author:  Bram

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "LoadedSample.h"

// A drop-off spot for one finished sound.
// Loader thread calls post(), audio thread calls tryCollect(),
// UI thread uses the source file.
class SampleMailbox
{
public:
    SampleMailbox() = default;

    // Loader thread: drop off a new sound.
    // If an older one was never picked up, it's simply replaced.
    void post(LoadedSample::Ptr newSample)
    {
        const juce::SpinLock::ScopedLockType lock(pendingLock);
        pendingSample = newSample;
    }

    // Audio thread: if a new sound is waiting, put it in 'target' and return true.
    // Never waits: if the loader holds the lock right now, try again next block.
    bool tryCollect(LoadedSample::Ptr& target)
    {
        const juce::SpinLock::ScopedTryLockType tryLock(pendingLock);

        if (!tryLock.isLocked() || pendingSample == nullptr)
            return false;

        target = pendingSample;
        pendingSample = nullptr;
        return true;
    }

    // UI thread only: which file this mailbox was last asked to load
    void setSourceFile(const juce::File& file) { sourceFile = file; }
    const juce::File& getSourceFile() const { return sourceFile; }

private:
    LoadedSample::Ptr pendingSample;
    juce::SpinLock pendingLock;
    juce::File sourceFile;

    JUCE_DECLARE_NON_COPYABLE(SampleMailbox)
};