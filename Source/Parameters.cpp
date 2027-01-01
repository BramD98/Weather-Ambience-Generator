/*
  ==============================================================================

	Parameters.cpp
	Created: 1 Nov 2025 11:45:02am
	Author:  bramd

  ==============================================================================
*/

#include "Parameters.h"
#include "Pluginprocessor.h"

template<typename T>
static void castParameter(juce::AudioProcessorValueTreeState& apvts,
	const juce::ParameterID& id, T& destination)
{
	destination = dynamic_cast<T>(apvts.getParameter(id.getParamID()));
	jassert(destination); // parameter does not exist or wrong type

}

juce::String MakeID(juce::String shortName, int slotIndex, juce::String fullName)
{
	return shortName + juce::String(slotIndex + 1) + "_" + fullName;
}


Parameters::Parameters(juce::AudioProcessorValueTreeState& apvts)
{
	for (int i{ 0 }; i < amountOfAmbSlots; ++i)
	{
		castParameter(apvts, juce::ParameterID{ MakeID("amb", i, "volume"), 1 }, ambienceParams[i].volumeParam);
		castParameter(apvts, juce::ParameterID{ MakeID("amb", i, "intensity"), 1 }, ambienceParams[i].intensityParam);
	}

	for (int i{ 0 }; i < amountOfOneShotSlots; ++i)
	{
		castParameter(apvts, juce::ParameterID{ MakeID("os",i,"volume"),1 }, oneShotParams[i].volumeParam);
		castParameter(apvts, juce::ParameterID{ MakeID("os",i,"random"),1 }, oneShotParams[i].randomParam);
		castParameter(apvts, juce::ParameterID{ MakeID("os",i,"minInterval"),1 }, oneShotParams[i].minIntervalParam);
		castParameter(apvts, juce::ParameterID{ MakeID("os",i,"maxInterval"),1 }, oneShotParams[i].maxIntervalParam);
	}

	castParameter(apvts, lowpassToggleParamID, lowpassToggleParam);


}
juce::AudioProcessorValueTreeState::ParameterLayout Parameters::createParameterLayout()
{

	juce::AudioProcessorValueTreeState::ParameterLayout layout;

	layout.add(std::make_unique<juce::AudioParameterBool>(lowpassToggleParamID, "lowpassToggle", false));

	for (int i{ 0 }; i < amountOfAmbSlots; ++i)
	{
		layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ MakeID("amb", i, "volume"),1 },
					"Ambience " + juce::String(i + 1) + " Volume", 
					juce::NormalisableRange<float>{-80.0f, 24.0f, 0.1f, 2.65f}, -80.0f));

		layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ MakeID("amb",i,"intensity"),1 },
					"Ambience " + juce::String(i + 1) + " Intensity",
					juce::NormalisableRange<float>{0.0f, 1.0f, 0.01f, 1.0f},0.0f));
	}

	for (int i{ 0 }; i < amountOfOneShotSlots; ++i)
	{
		layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ MakeID("os" , i, "random"),1 },
			"Oneshot " + juce::String(i + 1) + " Random",false));
		layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ MakeID("os", i, "volume"),1 },
			"Oneshot " + juce::String(i + 1) + " Volume",
			juce::NormalisableRange<float>{-24.0f, 24.0f, 0.1f, 1.0f}, 0.0f));
		layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ MakeID("os", i, "minInterval"),1 },
			"Oneshot " + juce::String(i + 1) + " Min Interval",
			juce::NormalisableRange<float>{0.0f, 600.0f, 1.0f, 1.0f},5.0f));
		layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ MakeID("os", i, "maxInterval"),1 },
			"Oneshot " + juce::String(i + 1) + " Max Interval",
			juce::NormalisableRange<float>{0.0f, 600.0f, 1.0f, 1.0f}, 15.0f));

	}
	return layout;

}

void Parameters::prepareToPlay(double sampleRate) noexcept
{
	double duration = 0.02;

	for (auto& ambience : ambienceParams)
	{
		ambience.volumeSmoother.reset(sampleRate, duration);
		ambience.intensitySmoother.reset(sampleRate, duration);
	}

	for (auto& oneShot : oneShotParams)
	{
		oneShot.volumeSmoother.reset(sampleRate,duration);
	}
}

void Parameters::reset() noexcept
{
	for (auto& ambience : ambienceParams)
	{
		ambience.volume = 0.0f;
		ambience.volumeSmoother.setCurrentAndTargetValue(
			juce::Decibels::decibelsToGain(ambience.volumeParam->get(), -80.0f));
		ambience.intensity = 0.0f;
		ambience.intensitySmoother.setCurrentAndTargetValue(ambience.intensityParam->get());
	}

	for (auto& oneShot : oneShotParams)
	{
		oneShot.volume = 0.0f;
		oneShot.volumeSmoother.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(oneShot.volumeParam->get()));
	}
}

void Parameters::update() noexcept
{
	for (auto& ambience : ambienceParams)
	{
		ambience.volumeSmoother.setTargetValue(juce::Decibels::decibelsToGain(ambience.volumeParam->get(), -80.0f));
		ambience.intensitySmoother.setTargetValue(ambience.intensityParam->get());
	}

	for (auto& oneShot : oneShotParams)
	{
		oneShot.volumeSmoother.setTargetValue(juce::Decibels::decibelsToGain(oneShot.volumeParam->get(), -80.0f));
		oneShot.random = oneShot.randomParam->get();
		oneShot.minInterval = oneShot.minIntervalParam->get();
		oneShot.maxInterval = oneShot.maxIntervalParam->get();
	}
	lowpassToggle = lowpassToggleParam->get();
}

void Parameters::smoothen() noexcept
{
	for (auto& ambience : ambienceParams)
	{
		ambience.volume = ambience.volumeSmoother.getNextValue();
		ambience.intensity = ambience.intensitySmoother.getNextValue();
	}

	for (auto& oneShot : oneShotParams)
	{
		oneShot.volume = oneShot.volumeSmoother.getNextValue();
	}
}
