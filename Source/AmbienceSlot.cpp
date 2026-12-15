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
    numLayers.store(juce::jlimit(1, maxLayers, newNumLayers));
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
    const int layerCount = numLayers.load();
    updateLayersGains(layerCount);
    const int numSamples = buffer.getNumSamples();

    for (int i{ 0 }; i < layerCount; ++i)
    {
        layers[i].passSampleToBuffer(buffer, 0, numSamples);
    }
}

int AmbienceSlot::getNumLayers() const
{
    return numLayers.load();
}

AudioSamplePlayer& AmbienceSlot::getLayer(int index)
{
    jassert(index >= 0 && index < maxLayers);
    return layers[index];
}

void AmbienceSlot::updateLayersGains(int layerCount)
{
    if (layerCount == 1)
    {
        applyLayerGain(layers[0], volume);
        return;
    }

    const float position = intensity * static_cast<float>(layerCount - 1);
    const int   lower = juce::jmin(static_cast<int>(position), layerCount - 2);
    const float frac = position - static_cast<float>(lower);
    const float angle = frac * juce::MathConstants<float>::halfPi;

    for (int i = 0; i < layerCount; ++i)
    {
        float layerGain = 0.0f;
        if (i == lower)          layerGain = std::cos(angle);
        else if (i == lower + 1) layerGain = std::sin(angle);

        applyLayerGain(layers[i], layerGain * volume);
    }
}

void AmbienceSlot::applyLayerGain(AudioSamplePlayer& layer, float targetGain)
{
    layer.setGain(targetGain);

    if (targetGain > 0.0f && !layer.getIsPlaying())
        layer.start();
    else if (targetGain <= 0.0f && layer.getIsPlaying() && layer.isSilent())
        layer.stop();
}
