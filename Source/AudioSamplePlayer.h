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
#include "SampleMailbox.h"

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
    SampleMailbox& getMailbox() { return mailbox; }

    // Temporary: forward to the mailbox, so FileLoader and the processor still compile. Removed in piece 4.
    void setSourceFile(const juce::File& file) { mailbox.setSourceFile(file); }
    const juce::File& getSourceFile() const { return mailbox.getSourceFile(); }

private:
    void scheduleNextRandomTrigger();
    LoadedSample::Ptr currentSoundSample;
   
    juce::AudioFormatManager formatManager;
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

    SampleMailbox mailbox; // Drops off audio, loader posts when ready, player collects
   

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSamplePlayer)
};