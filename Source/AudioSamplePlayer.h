/*
  ==============================================================================

    SamplePlayer.h
    Created: 2 Nov 2025 10:57:22am
    Author:  bramd

  ==============================================================================
*/
#pragma once
#include "JuceHeader.h"
#include "LoadedSample.h"

class AudioSamplePlayer
{
public:
    AudioSamplePlayer();

    void prepareSamplePlayer(double sampleRate, int samplesPerBlock);

  
    bool loadBuffer(LoadedSample::Ptr newSample, double newSourceSampleRate);

    void passSampleToBuffer(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples);

    
    void trigger();      
    void start();      
    void stop();         
    void rewind();
    void setGain(float newGain); 


    void setLoopMode(bool shouldLoop); 
    bool isLooping() const;

    
    void setRandomTriggerEnabled(bool enabled);
    void setRandomTriggerInterval(float minSeconds, float maxSeconds);
    bool isRandomTriggerEnabled() const;
    void getRandomTriggerInterval(float& minSeconds, float& maxSeconds) const;


    bool getIsPlaying() const;

    bool isSilent() const;
    void setSourceFile(const juce::File& file) { sourceFile = file; }
    const juce::File& getSourceFile() const { return sourceFile; }

private:
    void scheduleNextRandomTrigger();

   
    juce::AudioFormatManager formatManager;
    LoadedSample::Ptr currentSoundSample;
    LoadedSample::Ptr pendingSoundSample;  // drop-off spot: loader writes, audio thread picks up
    juce::SpinLock pendingLock;            // protects pendingSoundSample only  


    double sourceSampleRate = 0.0;
    double currentSampleRate = 0.0;

    
    int position = 0;
    bool isPlaying = false;
    juce::LinearSmoothedValue<float> gainSmoother{ 0.0f };

    
   std::atomic<bool> isLoaded = false;

    
    bool loopMode = true;

   
    std::atomic<bool> shouldTrigger{ false };  
    std::atomic<bool> randomTriggerEnabled{ false };  
    std::atomic<float> minRandomInterval{ 5.0f };  
    std::atomic<float> maxRandomInterval{ 10.0f }; 
    std::atomic<bool> needsRandomStart{ false };

    
    double samplesSinceLastTrigger = 0.0;
    double samplesToNextTrigger = 0.0;
    juce::Random random;
    juce::File sourceFile;
   

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSamplePlayer)
};