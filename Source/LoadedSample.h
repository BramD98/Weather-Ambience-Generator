/*
  ==============================================================================

    LoadedSample.h
    Created: 15 Dec 2026 12:54:42pm
    Author:  bramd

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>

class LoadedSample : public juce::ReferenceCountedObject
{
public:
    using Ptr = juce::ReferenceCountedObjectPtr<LoadedSample>;

    explicit LoadedSample(juce::AudioBuffer<float>&& newBuffer)
        : buffer(std::move(newBuffer))
    {}

    juce::AudioBuffer<float> buffer;
};