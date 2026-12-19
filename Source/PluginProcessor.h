/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once


#include <JuceHeader.h>
#include <memory>
#include "Parameters.h"
#include "WeatherFetcher.h"
#include "WeatherManager.h"
#include "AudioSamplePlayer.h"
#include "WeatherAudioMapper.h"
#include "AmbienceSlot.h"
#include "SampleLoader.h"
#include "OneShotSlot.h"



//==============================================================================
/**
*/
class WeatherAmbienceGeneratorAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    WeatherAmbienceGeneratorAudioProcessor();
    ~WeatherAmbienceGeneratorAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    Parameters params;
    WeatherManager* getWeatherManager() { return weatherManager.get(); }

    void updateWeatherParameters(const WeatherFetcher::WeatherData& data);

    // Loopers
    AmbienceSlot windSlot;

    AmbienceSlot rainSlot;

    AmbienceSlot fireSlot;

    AmbienceSlot citySlot;

    AmbienceSlot waterSlot;

    //One Shots
    OneShotSlot thunderSlot;
    OneShotSlot earthquakeSlot;
    OneShotSlot beastSlot;
   
    
   
    juce::dsp::StateVariableTPTFilter<float> lowPassFilter;
    juce::dsp::Limiter<float> limiter;

    bool loadFileIntoPlayer(AudioSamplePlayer& player, const juce::File& file);
    bool loadFolderIntoSlot(AmbienceSlot& slot, const juce::File& folder);
    bool loadFolderIntoOneShotSlot(OneShotSlot& slot, const juce::File& folder);
    bool isLoadingSamples() const { return sampleLoader.getNumPendingJobs() > 0; }
    


private:
    //==============================================================================
    std::unique_ptr <WeatherManager> weatherManager;
    WeatherAudioMapper weatherMapper;
    void PrepareSamplePlayers(double sampleRate, int samplesPerBlock);
    void loadDefaultSoundSet(double sampleRate);
    bool loadLoopFolder(AmbienceSlot& slot, const juce::File& folder, double sampleRate);
    bool loadOneShotFolder(OneShotSlot& slot, const juce::File& folder, double sampleRate);
    void ProcessSamplePlayers(juce::AudioBuffer<float>& buffer);
    float lowpassCutoffFreq = 1750.0f;
    float calculateSmartGainCompensation();
    double loadedSampleRate = 0.0;
    SampleLoader sampleLoader; // must stay below the players: destroyed (and its thread stopped) first
    void reloadAllPlayers(double sampleRate);
  
  
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WeatherAmbienceGeneratorAudioProcessor)
};
