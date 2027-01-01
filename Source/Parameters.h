/*
  ==============================================================================

    Parameters.h
    Created: 1 Nov 2025 11:45:02am
    Author:  bramd

  ==============================================================================
*/
#pragma once
#include <JuceHeader.h>
#include "SlotLimits.h"
#include <array>

const juce::ParameterID lowpassToggleParamID{ "lowpassToggle",1 };

juce::String MakeID(juce::String shortName, int slotIndex, juce::String fullName);

struct AmbienceParams {
    juce::AudioParameterFloat* volumeParam{ nullptr };
    juce::LinearSmoothedValue<float> volumeSmoother;
    float volume{ 0.0f };

    juce::AudioParameterFloat* intensityParam{ nullptr };
    juce::LinearSmoothedValue<float> intensitySmoother;
    float intensity{ 0.0f };
};

struct OneShotParams {
    juce::AudioParameterFloat* volumeParam{ nullptr };
    juce::LinearSmoothedValue<float> volumeSmoother;
    float volume{ 0.0f };

    juce::AudioParameterBool* randomParam{ nullptr };
    bool random{ false };

    juce::AudioParameterFloat* minIntervalParam{ nullptr };
    float minInterval{ 5.0f };
    juce::AudioParameterFloat* maxIntervalParam{ nullptr };
    float maxInterval{ 15.0f };


};


class Parameters {
public:
    Parameters(juce::AudioProcessorValueTreeState& apvts);
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    std::array<AmbienceParams, amountOfAmbSlots> ambienceParams;
    std::array<OneShotParams, amountOfOneShotSlots> oneShotParams;

    void prepareToPlay(double sampleRate) noexcept;
    void reset() noexcept;
    void smoothen() noexcept;
    void update()noexcept;

    bool lowpassToggle = false;

private:
    juce::AudioParameterBool* lowpassToggleParam;
};
