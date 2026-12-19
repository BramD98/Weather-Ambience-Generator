/*
  ==============================================================================

	This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ProtectYourEars.h"
#include <algorithm>

static juce::String loadApiKey()
{
	auto apiTxtFile = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
		.getChildFile("Ambience Mixer")
		.getChildFile("apikey.txt");
	if (!apiTxtFile.existsAsFile())
	{
		DBG("API key file not found: " + apiTxtFile.getFullPathName());
		return {};
	}
	return apiTxtFile.loadFileAsString().trim();
}

static juce::File getDefaultSoundSetFolder()
{
	auto exeFile = juce::File::getSpecialLocation(juce::File::currentExecutableFile);
	return exeFile.getParentDirectory()
		.getChildFile("SoundSets")
		.getChildFile("Default");
}
static juce::Array<juce::File> getSortedAudioFiles(const juce::File& folder)
{
	auto files = folder.findChildFiles(juce::File::findFiles, false, "*.wav;*.aif;*.aiff;*.flac");

	std::sort(files.begin(), files.end(),
		[](const juce::File& a, const juce::File& b)
		{
			return a.getFileName().compareNatural(b.getFileName()) < 0;
		});

	return files;
}

//==============================================================================
WeatherAmbienceGeneratorAudioProcessor::WeatherAmbienceGeneratorAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
	: AudioProcessor(BusesProperties()
#if ! JucePlugin_IsMidiEffect
#if ! JucePlugin_IsSynth
		.withInput("Input", juce::AudioChannelSet::stereo(), true)
#endif
		.withOutput("Output", juce::AudioChannelSet::stereo(), true)
#endif
	), apvts(*this, nullptr, "Parameters", Parameters::createParameterLayout()), params(apvts)
#endif
{
	weatherManager = std::make_unique<WeatherManager>(loadApiKey());
	lowPassFilter.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
}

WeatherAmbienceGeneratorAudioProcessor::~WeatherAmbienceGeneratorAudioProcessor()
{}

//==============================================================================
const juce::String WeatherAmbienceGeneratorAudioProcessor::getName() const
{
	return JucePlugin_Name;
}

bool WeatherAmbienceGeneratorAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
	return true;
#else
	return false;
#endif
}

bool WeatherAmbienceGeneratorAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
	return true;
#else
	return false;
#endif
}

bool WeatherAmbienceGeneratorAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
	return true;
#else
	return false;
#endif
}

double WeatherAmbienceGeneratorAudioProcessor::getTailLengthSeconds() const
{
	return 0.0;
}

int WeatherAmbienceGeneratorAudioProcessor::getNumPrograms()
{
	return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
	// so this should be at least 1, even if you're not really implementing programs.
}

int WeatherAmbienceGeneratorAudioProcessor::getCurrentProgram()
{
	return 0;
}

void WeatherAmbienceGeneratorAudioProcessor::setCurrentProgram(int index)
{}

const juce::String WeatherAmbienceGeneratorAudioProcessor::getProgramName(int index)
{
	return {};
}

void WeatherAmbienceGeneratorAudioProcessor::changeProgramName(int index, const juce::String& newName)
{}

//==============================================================================
void WeatherAmbienceGeneratorAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
	params.prepareToPlay(sampleRate);
	params.reset();
	PrepareSamplePlayers(sampleRate, samplesPerBlock);
	if (loadedSampleRate == 0.0)
		loadDefaultSoundSet(sampleRate);
	else if (sampleRate != loadedSampleRate)
		reloadAllPlayers(sampleRate);

	loadedSampleRate = sampleRate;

	juce::dsp::ProcessSpec spec;
	spec.sampleRate = sampleRate;
	spec.maximumBlockSize = juce::uint32(samplesPerBlock);
	spec.numChannels = 2;
	lowPassFilter.reset();
	lowPassFilter.prepare(spec);
	lowPassFilter.setCutoffFrequency(lowpassCutoffFreq);
	limiter.setThreshold(0.0f);
	limiter.setRelease(50.0f);
	limiter.prepare(spec);

}

void WeatherAmbienceGeneratorAudioProcessor::releaseResources()
{
	// When playback stops, you can use this as an opportunity to free up any
	// spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool WeatherAmbienceGeneratorAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
	juce::ignoreUnused(layouts);
	return true;
#else
	// This is the place where you check if the layout is supported.
	// In this template code we only support mono or stereo.
	// Some plugin hosts, such as certain GarageBand versions, will only
	// load plugins that support stereo bus layouts.
	if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
		&& layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
		return false;

	// This checks if the input layout matches the output layout
#if ! JucePlugin_IsSynth
	if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
		return false;
#endif

	return true;
#endif
}
#endif

void WeatherAmbienceGeneratorAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
	juce::ScopedNoDenormals noDenormals;
	buffer.clear();

	params.update();
	for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
		params.smoothen();

	windSlot.setVolume(params.windGain);
	windSlot.setIntensity(params.windCrossfade / 2.0f);
	rainSlot.setVolume(params.rainGain);
	rainSlot.setIntensity(params.rainCrossfade / 2.0f);
	fireSlot.setVolume(params.fireGain);
	fireSlot.setIntensity(params.fireCrossfade / 2.0f);
	citySlot.setVolume(params.cityGain);
	citySlot.setIntensity(params.cityCrossfade / 2.0f);
	waterSlot.setVolume(params.waterGain);
	waterSlot.setIntensity(params.waterCrossfade / 2.0f);


	thunderSlot.setRandomTrigger(params.randomThunderToggle, params.minIntThunder, params.maxIntThunder);
	thunderSlot.setVolume(params.randomThunderGain);
	thunderSlot.setVolumeVariation(3.0f);
	thunderSlot.setPitchVariation(12.0f);

	earthquakeSlot.setRandomTrigger(params.randomEarthquakeToggle, params.minIntEarthquake, params.maxIntEarthquake);
	earthquakeSlot.setVolume(params.randomEarthquakeGain);
	earthquakeSlot.setVolumeVariation(3.0f);
	earthquakeSlot.setPitchVariation(0.0f);

	beastSlot.setRandomTrigger(params.randomBeastToggle, params.minIntBeast, params.maxIntBeast);
	beastSlot.setVolume(params.randomBeastGain);
	beastSlot.setVolumeVariation(3.0f);
	beastSlot.setPitchVariation(0.0f);


	ProcessSamplePlayers(buffer);

	float compensation = calculateSmartGainCompensation();
	if (compensation < 1.0f)
	{
		buffer.applyGain(compensation);
	}
	juce::dsp::AudioBlock<float> block(buffer);

	juce::dsp::ProcessContextReplacing<float> context(block);
	if (params.lowpassToggle)
	{

		lowPassFilter.setCutoffFrequency(lowpassCutoffFreq);
		lowPassFilter.process(context);
	}
	limiter.process(context);
	protectYourEars(buffer);


}

//==============================================================================
bool WeatherAmbienceGeneratorAudioProcessor::hasEditor() const
{
	return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* WeatherAmbienceGeneratorAudioProcessor::createEditor()
{
	return new WeatherAmbienceGeneratorAudioProcessorEditor(*this);
	//return new juce::GenericAudioProcessorEditor(this);
}

//==============================================================================
void WeatherAmbienceGeneratorAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
	// Create a ValueTree to store the plugin state
	juce::ValueTree state("PluginState");

	// Store all parameters from the APVTS
	auto parametersState = apvts.copyState();
	state.addChild(parametersState, -1, nullptr);

	// Convert the ValueTree to XML
	auto xml = state.createXml();

	// Copy the XML into the binary data block
	if (xml != nullptr)
		copyXmlToBinary(*xml, destData);
}

void WeatherAmbienceGeneratorAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
	// Convert the binary data back to XML
	auto xmlState = getXmlFromBinary(data, sizeInBytes);

	if (xmlState != nullptr)
	{
		// Convert XML back to ValueTree
		auto state = juce::ValueTree::fromXml(*xmlState);

		if (state.isValid())
		{
			// Look for the parameters child
			auto parametersState = state.getChildWithName("Parameters");

			if (parametersState.isValid())
			{
				// Restore the APVTS state
				apvts.replaceState(parametersState);
			}
		}
	}
}

bool WeatherAmbienceGeneratorAudioProcessor::loadFileIntoPlayer(AudioSamplePlayer& player, const juce::File& file)
{
	const double sampleRate = getSampleRate();

	if (sampleRate <= 0.0)
		return false;

	return sampleLoader.loadFile(file, player.getMailbox(), sampleRate);
}

bool WeatherAmbienceGeneratorAudioProcessor::loadFolderIntoSlot(AmbienceSlot& slot, const juce::File& folder)
{
	const double sampleRate = getSampleRate();

	if (sampleRate <= 0.0)
		return false;

	return loadLoopFolder(slot, folder, sampleRate);
}

bool WeatherAmbienceGeneratorAudioProcessor::loadLoopFolder(AmbienceSlot& slot, const juce::File& folder, double sampleRate)
{
	auto files = getSortedAudioFiles(folder);
	const int numToLoad = juce::jmin(files.size(), AmbienceSlot::maxLayers);

	if (numToLoad == 0)
	{
		DBG("No audio files in " + folder.getFullPathName());
		return false;
	}

	slot.setNumLayers(numToLoad);

	for (int i = 0; i < numToLoad; ++i)
		sampleLoader.loadFile(files[i], slot.getLayer(i).getMailbox(), sampleRate);
	for (int i = numToLoad; i < AmbienceSlot::maxLayers; ++i)
		slot.getLayer(i).getMailbox().setSourceFile(juce::File{});

	return true;
}

bool WeatherAmbienceGeneratorAudioProcessor::loadOneShotFolder(OneShotSlot& slot, const juce::File& folder, double sampleRate)
{
	auto files = getSortedAudioFiles(folder);
	const int numToLoad = juce::jmin(files.size(), OneShotSlot::maxFiles);

	if (numToLoad == 0)
	{
		DBG("No audio files in " + folder.getFullPathName());
		return false;
	}

	slot.setNumFiles(numToLoad);

	// One loader job per file: file i goes to shelf place i
	for (int i = 0; i < numToLoad; ++i)
		sampleLoader.loadFile(files[i], slot.getFileMailbox(i), sampleRate);

	// Places we don't use anymore: forget their file name (for the list and for reloads)
	for (int i = numToLoad; i < OneShotSlot::maxFiles; ++i)
		slot.getFileMailbox(i).setSourceFile(juce::File{});

	return true;
}

void WeatherAmbienceGeneratorAudioProcessor::PrepareSamplePlayers(double sampleRate, int samplesPerBlock)
{
	windSlot.prepare(sampleRate, samplesPerBlock);
	rainSlot.prepare(sampleRate, samplesPerBlock);
	fireSlot.prepare(sampleRate, samplesPerBlock);
	citySlot.prepare(sampleRate, samplesPerBlock);
	waterSlot.prepare(sampleRate, samplesPerBlock);

	thunderSlot.prepare(sampleRate);
	earthquakeSlot.prepare(sampleRate);
	beastSlot.prepare(sampleRate);

}

void WeatherAmbienceGeneratorAudioProcessor::ProcessSamplePlayers(juce::AudioBuffer<float>& buffer)
{
	windSlot.process(buffer);
	rainSlot.process(buffer);
	fireSlot.process(buffer);
	citySlot.process(buffer);
	waterSlot.process(buffer);
	thunderSlot.process(buffer);
	earthquakeSlot.process(buffer);
	beastSlot.process(buffer);
}



//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
	return new WeatherAmbienceGeneratorAudioProcessor();
}

void WeatherAmbienceGeneratorAudioProcessor::updateWeatherParameters(const WeatherFetcher::WeatherData& data)
{
	DBG("=== updateWeatherParameters called ===");

	if (!data.isValid)
	{
		DBG("ERROR: Data is invalid!");
		return;
	}


	auto audioParams = weatherMapper.mapWeatherToAudio(data);
	// Convert linear gain (0-1) to decibels for the gain parameters
	float windGainDB = juce::Decibels::gainToDecibels(audioParams.windGain, -80.0f);
	float rainGainDB = juce::Decibels::gainToDecibels(audioParams.rainGain, -80.0f);


	// Update APVTS parameters directly (this is called from message thread, so it's safe)
	auto* windCrossfadeParam = apvts.getParameter(windCrossfadeParamID.getParamID());
	auto* windGainParam = apvts.getParameter(windGainParamID.getParamID());
	auto* rainCrossfadeParam = apvts.getParameter(rainCrossfadeParamID.getParamID());
	auto* rainGainParam = apvts.getParameter(rainGainParamID.getParamID());

	if (windCrossfadeParam && windGainParam && rainCrossfadeParam && rainGainParam)
	{
		// Crossfade: 0-2 range, needs to be normalized to 0-1 for APVTS
		float normalizedWindCrossfade = audioParams.windIntensity / 2.0f;
		float normalizedRainCrossfade = audioParams.rainIntensity / 2.0f;

		// Gain: convert dB to normalized range (-80 to 24 dB)
		// Using the NormalisableRange from your parameter layout
		juce::NormalisableRange<float> gainRange{ -80.0f, 24.0f, 0.1f, 2.65f };
		float normalizedWindGain = gainRange.convertTo0to1(windGainDB);
		float normalizedRainGain = gainRange.convertTo0to1(rainGainDB);


		// Set the values
		windCrossfadeParam->setValueNotifyingHost(normalizedWindCrossfade);
		windGainParam->setValueNotifyingHost(normalizedWindGain);
		rainCrossfadeParam->setValueNotifyingHost(normalizedRainCrossfade);
		rainGainParam->setValueNotifyingHost(normalizedRainGain);


	}
	else
	{
		DBG("ERROR: Could not get parameters!");
	}
}

float WeatherAmbienceGeneratorAudioProcessor::calculateSmartGainCompensation()
{

	int activeCount = 0;
	const float activeThreshold = juce::Decibels::decibelsToGain(-40.0f); // dB as linear gain

	if (params.windGain > activeThreshold) activeCount++;
	if (params.rainGain > activeThreshold) activeCount++;
	if (params.fireGain > activeThreshold) activeCount++;
	if (params.cityGain > activeThreshold) activeCount++;
	if (params.waterGain > activeThreshold) activeCount++;


	if (activeCount >= 3)
	{
		// Gentle reduction: -1.5 dB for 3 elements, -3 dB for 4, -4.5 dB for 5
		float compensationDb = -1.5f * (activeCount - 2);
		return juce::Decibels::decibelsToGain(compensationDb);
	}

	return 1.0f; // No compensation needed
}

void WeatherAmbienceGeneratorAudioProcessor::reloadAllPlayers(double sampleRate)
{
	for (auto* slot : { &windSlot, &rainSlot, &fireSlot, &citySlot, &waterSlot })
	{
		for (int i = 0; i < AmbienceSlot::maxLayers; ++i)
		{
			auto& layer = slot->getLayer(i);
			const auto file = layer.getMailbox().getSourceFile();

			if (file != juce::File{})
				sampleLoader.loadFile(file, layer.getMailbox(), sampleRate);
		}
	}

	for (auto* slot : { &thunderSlot, &earthquakeSlot, &beastSlot })
	{
		for (int i = 0; i < OneShotSlot::maxFiles; ++i)
		{
			auto& mailbox = slot->getFileMailbox(i);
			const auto file = mailbox.getSourceFile();

			if (file != juce::File{})
				sampleLoader.loadFile(file, mailbox, sampleRate);
		}
	}
}

void WeatherAmbienceGeneratorAudioProcessor::loadDefaultSoundSet(double sampleRate)
{
	const auto soundSet = getDefaultSoundSetFolder();
	const auto loops = soundSet.getChildFile("Loops");
	const auto oneShots = soundSet.getChildFile("OneShots");

	loadLoopFolder(windSlot, loops.getChildFile("Wind"), sampleRate);
	loadLoopFolder(rainSlot, loops.getChildFile("Rain"), sampleRate);
	loadLoopFolder(fireSlot, loops.getChildFile("Fire"), sampleRate);
	loadLoopFolder(citySlot, loops.getChildFile("City"), sampleRate);
	loadLoopFolder(waterSlot, loops.getChildFile("Water"), sampleRate);

	loadOneShotFolder(thunderSlot,oneShots.getChildFile("Thunder"), sampleRate);
	loadOneShotFolder(earthquakeSlot,oneShots.getChildFile("Earthquake"), sampleRate);
	loadOneShotFolder(beastSlot,oneShots.getChildFile("Beast"), sampleRate);
}
bool WeatherAmbienceGeneratorAudioProcessor::loadFolderIntoOneShotSlot(OneShotSlot& slot, const juce::File& folder)
{
	const double sampleRate = getSampleRate();

	if (sampleRate <= 0.0)
		return false;

	return loadOneShotFolder(slot, folder, sampleRate);
}



