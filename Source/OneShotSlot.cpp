/*
  ==============================================================================

    OneShotSlot.cpp
    Created: 19 Dec 2026 3:03:49pm
    Author:  Bram

  ==============================================================================
*/

#include "OneShotSlot.h"
void OneShotSlot::prepare(double sampleRate)
{
    this->sampleRate = sampleRate;
    randomEnabled = false;
    volume.reset(sampleRate, 0.05);   // 50 ms ramp, same as the players

    // Start from silence: no voice is playing
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.sample = nullptr;
        voice.position = 0;
    }
}

void OneShotSlot::setVolume(float newVolumeLinear)
{
    volume.setTargetValue(juce::jmax(0.0f, newVolumeLinear));
}

void OneShotSlot::triggerNow()
{
    triggerRequested.store(true);     // just a note: the audio thread decides
}

void OneShotSlot::setNumFiles(int newNumFiles)
{
    numFiles.store(juce::jlimit(0, maxFiles, newNumFiles));
}

int OneShotSlot::getNumFiles() const
{
    return numFiles.load();
}

SampleMailbox& OneShotSlot::getFileMailbox(int index)
{
    jassert(index >= 0 && index < maxFiles);
    return fileMailboxes[index];
}
void OneShotSlot::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();
    const int numOutputChannels = buffer.getNumChannels();
    // 1. New sounds from the loader? Take them (never waits)
    for (int i = 0; i < maxFiles; ++i)
        fileMailboxes[i].tryCollect(files[i]);

    // 2. Did the UI leave a trigger note? Read it AND clear it in one step
    if (triggerRequested.exchange(false))
        startVoice();
    // 2b. Random hits: count down, fire at zero, then draw the next wait
    if (randomEnabled)
    {
        samplesUntilNext -= numSamples;

        if (samplesUntilNext <= 0)
        {
            startVoice();
            drawNextInterval();
        }
    }

    // 3. Play every active voice
   

    for (int i = 0; i < numSamples; ++i)
    {
        const float g = volume.getNextValue();   // one volume step per sample

        for (auto& voice : voices)
        {
            if (!voice.active)
                continue;

            const auto& source = voice.sample->buffer;

            // Reached the end of the sound? This voice is free again
            if (voice.position >= source.getNumSamples())
            {
                voice.active = false;
                voice.sample = nullptr;   // let go; the loader's list still holds it
                continue;
            }

            const int numSourceChannels = source.getNumChannels();

            for (int channel = 0; channel < numOutputChannels; ++channel)
            {
                // Mono file: both speakers read channel 0
                const int sourceChannel = juce::jmin(channel, numSourceChannels - 1);
                buffer.addSample(channel, i, source.getSample(sourceChannel, voice.position) * g);
            }

            ++voice.position;
        }
    }
}

void OneShotSlot::startVoice()
{
    const int fileCount = numFiles.load();

    if (fileCount == 0)
        return;

    int fileIndex = 0;

    if (fileCount == 1)
    {
        fileIndex = 0;                                   // only one file: nothing to choose
    }
    else if (lastFileIndex >= 0 && lastFileIndex < fileCount)
    {
        fileIndex = random.nextInt(fileCount - 1);       // pick among the OTHER files...
        if (fileIndex >= lastFileIndex)
            ++fileIndex;                                 // ...by skipping over the last one
    }
    else
    {
        fileIndex = random.nextInt(fileCount);           // first hit (or new folder): any file
    }

    if (files[fileIndex] == nullptr)
        return;

    // Give it to the first free voice
    for (auto& voice : voices)
    {
        if (!voice.active)
        {
            voice.sample = files[fileIndex];
            voice.position = 0;
            voice.active = true;
            lastFileIndex = fileIndex;   // remember it only once it really plays
            return;
        }
    }

    // All 4 voices busy: this hit is dropped for now.
    
}

void OneShotSlot::setRandomTrigger(bool enabled, float minSeconds, float maxSeconds)
{
    minIntervalSeconds = juce::jmax(0.1f, minSeconds);
    maxIntervalSeconds = juce::jmax(minIntervalSeconds, maxSeconds);

    // Just switched on? Wait one interval before the first hit
    if (enabled && !randomEnabled)
        drawNextInterval();

    randomEnabled = enabled;
}

void OneShotSlot::drawNextInterval()
{
    const float seconds = minIntervalSeconds
        + random.nextFloat() * (maxIntervalSeconds - minIntervalSeconds);
    samplesUntilNext = static_cast<int>(seconds * sampleRate);
}