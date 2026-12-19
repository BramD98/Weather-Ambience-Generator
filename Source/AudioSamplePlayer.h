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
    void passSampleToBuffer(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples);

    void start();      
    void stop();         
    void setGain(float newGain); 

    
   


    bool getIsPlaying() const;

    bool isSilent() const;
    SampleMailbox& getMailbox() { return mailbox; }

private:
   
    LoadedSample::Ptr currentSoundSample; 
    int position = 0;
    bool isPlaying = false;
    juce::LinearSmoothedValue<float> gainSmoother{ 0.0f };
    juce::Random random;
    SampleMailbox mailbox; // Drops off audio, loader posts when ready, player collects
    bool needsRandomStart{ false };   // audio thread only: jump to a random spot on the next block
   

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioSamplePlayer)
};