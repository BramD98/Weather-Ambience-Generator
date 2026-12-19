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
    fadeStep = 1.0f / static_cast<float>(0.005 * sampleRate);   // 5 ms from 1 to 0

    // Start from silence: no voice is playing
    for (auto& voice : voices)
    {
        voice.active = false;
        voice.sample = nullptr;
        voice.position = 0;
        voice.fadingOut = false;
        voice.fadeGain = 1.0f;
        voice.nextSample = nullptr;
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

            // Reached the end of the sound? Start the waiting hit, or free the voice
            if (voice.position >= source.getNumSamples())
            {
                finishVoice(voice);
                continue;
            }

            const int numSourceChannels = source.getNumChannels();
            const float voiceGain = g * voice.fadeGain * voice.hitGain;
            const int length = source.getNumSamples();
            const int index = static_cast<int>(voice.position);                   // the sample before us
            const int nextIndex = juce::jmin(index + 1, length - 1);              // the sample after us (never past the end)
            const float frac = static_cast<float>(voice.position - index);       // how far between them, 0..1

            for (int channel = 0; channel < numOutputChannels; ++channel)
            {
                const int sourceChannel = juce::jmin(channel, numSourceChannels - 1);
                const float a = source.getSample(sourceChannel, index);
                const float b = source.getSample(sourceChannel, nextIndex);
                const float value = a + frac * (b - a);                          // straight line from a to b

                buffer.addSample(channel, i, value * voiceGain);
            }

            voice.position += voice.rate;      // was ++voice.position

            // Being stolen? Turn down a little; at 0 the waiting hit takes over
            if (voice.fadingOut)
            {
                voice.fadeGain -= fadeStep;

                if (voice.fadeGain <= 0.0f)
                    finishVoice(voice);
            }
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
            voice.startedAt = ++startCounter;
            voice.fadeGain = 1.0f;
            voice.hitGain = drawHitGain();
            voice.rate = drawRate();
            voice.fadingOut = false;
            return;
        }
    }

    // All voices busy: steal the oldest one
    Voice* oldest = &voices[0];

    for (auto& voice : voices)
    {
        if (voice.startedAt < oldest->startedAt)
            oldest = &voice;
    }

    oldest->fadingOut = true;                 // fade the old sound out...
    oldest->nextSample = files[fileIndex];    // ...then this one starts
    oldest->startedAt = ++startCounter;       // it now counts as the newest
    lastFileIndex = fileIndex;
    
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
void OneShotSlot::finishVoice(Voice& voice)
{
    // A stolen hit waiting? It starts now on this voice. Otherwise the voice is free.
    voice.sample = voice.nextSample;
    voice.nextSample = nullptr;
    voice.position = 0;
    voice.fadeGain = 1.0f;
    voice.fadingOut = false;
    voice.active = (voice.sample != nullptr);
    voice.hitGain = drawHitGain();   // the waiting hit gets its own level too
    voice.rate = drawRate();
}
void OneShotSlot::setVolumeVariation(float newDb)
{
    volumeVariationDb = juce::jlimit(0.0f, 12.0f, newDb);
}

float OneShotSlot::drawHitGain()
{
    // Random number between -X and +X dB, turned into a gain factor
    const float db = (random.nextFloat() * 2.0f - 1.0f) * volumeVariationDb;
    return juce::Decibels::decibelsToGain(db);
}
void OneShotSlot::setPitchVariation(float newSemitones)
{
    pitchVariationSemitones = juce::jlimit(0.0f, 12.0f, newSemitones);
}

double OneShotSlot::drawRate()
{
    // Random number between -X and +X semitones, turned into a speed
    const double semitones = (random.nextDouble() * 2.0 - 1.0) * pitchVariationSemitones;
    return std::pow(2.0, semitones / 12.0);
}