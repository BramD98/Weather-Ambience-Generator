/*
  ==============================================================================

    AmbienceSlot.cpp
    Created: 4 Dec 2026 3:29:50pm
    Author:  bramd

  ==============================================================================
*/

#include "AmbienceSlot.h"

void AmbienceSlot::prepare(double sampleRate, int samplesPerBlock)
{
    for (auto& layer : layers)
    {
        layer.prepareSamplePlayer(sampleRate, samplesPerBlock);
    }
}

void AmbienceSlot::setNumLayers(int newNumLayers)
{
    numLayers = juce::jlimit(1, maxLayers, newNumLayers);
}

void AmbienceSlot::setIntensity(float newIntensity)
{
    intensity = juce::jlimit(0.0f, 1.0f, newIntensity);
}

void AmbienceSlot::setVolume(float newVolumeLinear)
{
    volume = juce::jmax(0.0f, newVolumeLinear);
}

void AmbienceSlot::process(juce::AudioBuffer<float>& buffer)
{
    const int numSamples = buffer.getNumSamples();

    for (int i{ 0 }; i < numLayers; ++i)
    {
        layers[i].passSampleToBuffer(buffer, 0, numSamples);
    }
}

int AmbienceSlot::getNumLayers() const
{
    return layers.size();
}

AudioSamplePlayer& AmbienceSlot::getLayer(int index)
{
    jassert(index >= 0 && index < maxLayers);
    return layers[index];
}
