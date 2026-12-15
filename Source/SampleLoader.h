/*
  ==============================================================================

    SampleLoader.h
    Created: 5 Dec 2026 3:42:14pm
    Author:  bramd

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "AudioSamplePlayer.h"

class SampleLoader : private juce::Thread
{
public:
    SampleLoader();
    ~SampleLoader() override;

    bool loadFileIntoPlayer(const juce::File& file, AudioSamplePlayer& player, double targetSampleRate);

private:
    void run() override;
    bool readAndResample(const juce::File& file, double targetSampleRate, juce::AudioBuffer<float>& outBuffer);
    void freeUnusedSamples();

    juce::ReferenceCountedArray<LoadedSample> allSamples;

    juce::AudioFormatManager formatManager;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SampleLoader)
};