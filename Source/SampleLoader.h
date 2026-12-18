/*
  ==============================================================================

    SampleLoader.h
    Created: 5 Dec 2026 3:42:14pm
    Author:  bramd

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "AudioSamplePlayer.h"
#include <deque>
#include <atomic>

class SampleLoader : private juce::Thread
{
public:
    SampleLoader();
    ~SampleLoader() override;

    bool loadFileIntoPlayer(const juce::File& file, AudioSamplePlayer& player, double targetSampleRate);
    int getNumPendingJobs()const { return pendingJobs.load(); }

private:
    void run() override;
    bool readAndResample(const juce::File& file, double targetSampleRate, juce::AudioBuffer<float>& outBuffer);
    void freeUnusedSamples();

    juce::ReferenceCountedArray<LoadedSample> allSamples;

    juce::AudioFormatManager formatManager;
    struct LoadJob
    {
        juce::File file;
        AudioSamplePlayer* player = nullptr;
        double sampleRate = 0.0;
    };

    void loadNow(const LoadJob& job);
    std::atomic<int> pendingJobs{ 0 };

    std::deque<LoadJob> jobs;      // the to-do list
    juce::CriticalSection jobLock; // protects jobs: UI thread adds, loader thread takes

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SampleLoader)
};