/*
  ==============================================================================

	AmbienceSlot.h
	Created: 4 Dec 2026 3:29:50pm
	Author:  bramd

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <array>
#include "AudioSamplePlayer.h"

class AmbienceSlot
{
public:
	static constexpr int maxLayers{ 5 };

	void prepare(double sampleRate, int samplesPerBlock);
	void setNumLayers(int newNumLayers);
	void setIntensity(float newIntensity);
	void setVolume(float newVolumeLinear);
	void process(juce::AudioBuffer<float>& buffer);
	int getNumLayers() const;

	AudioSamplePlayer& getLayer(int index);

private:
	std::array<AudioSamplePlayer, maxLayers> layers;
	std::atomic<int> numLayers{ 1 };
	float intensity{ 0.0f };
	float volume{ 1.0f };

	void updateLayersGains(int layerCount);
	void applyLayerGain(AudioSamplePlayer& layer, float targetGain);
};
