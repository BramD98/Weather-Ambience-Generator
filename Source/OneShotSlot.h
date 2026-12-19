/*
  ==============================================================================

    OneShotSlot.h
    Created: 19 Dec 2026 1:10:59pm
    Author:  Bram

  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include "LoadedSample.h"
#include "SampleMailbox.h"

class OneShotSlot
{
public:
    OneShotSlot() = default;
    static constexpr int maxFiles{ 8 };
    static constexpr int maxVoices{ 4 };

    // --- audio thread (or prepareToPlay) ---
    void prepare(double sampleRate);
    void setVolume(float newVolumeLinear);
    void setRandomTrigger(bool enabled, float minSeconds, float maxSeconds);
    void setVolumeVariation(float newDb);   // +/- dB per hit, 0 = off
    void setPitchVariation(float newSemitones);
    void process(juce::AudioBuffer<float>& buffer);

    // --- UI thread ---
    void triggerNow();                      // only leaves a note for the audio thread
    void setNumFiles(int newNumFiles);
    int getNumFiles() const;
    SampleMailbox& getFileMailbox(int index);

private:
    // One sound that is playing right now
    struct Voice
    {
        LoadedSample::Ptr sample;      // which sound (holding it keeps it alive)
        double position{ 0.0 };        // where in the sound we are (can be between two samples)
        double rate{ 1.0 };            // how fast we move: 1 = normal, 1.06 = +1 semitone
        bool active{ false };          // is this voice playing?

        juce::uint32 startedAt{ 0 };   // start number: bigger = started later
        bool fadingOut{ false };       // being stolen: fading to silence
        float fadeGain{ 1.0f };        // 1 = full level, 0 = silent
        LoadedSample::Ptr nextSample;  // the hit that waits for the fade to finish
        float hitGain{ 1.0f };         // this hit's random level (drawn at its start)
    };

    void startVoice();              // audio thread: pick a file, give it to a free voice
    void finishVoice(Voice& voice);   // audio thread: start the waiting hit, or free the voice
    void drawNextInterval();        // audio thread: pick when the next random hit comes
    float drawHitGain();           // audio thread: random level for a new hit
    double drawRate();

    std::array<SampleMailbox, maxFiles> fileMailboxes;   // loader posts here
    std::array<LoadedSample::Ptr, maxFiles> files;       // audio thread only
    std::atomic<int> numFiles{ 0 };                      // UI writes, audio reads

    std::array<Voice, maxVoices> voices;                 // audio thread only
    std::atomic<bool> triggerRequested{ false };         // UI writes, audio reads + clears

    juce::LinearSmoothedValue<float> volume{ 0.0f };     // audio thread only
    juce::Random random;                                 // audio thread only

    double sampleRate{ 44100.0 };          // set in prepare
    bool randomEnabled{ false };           // audio thread only
    float minIntervalSeconds{ 5.0f };      // audio thread only
    float maxIntervalSeconds{ 10.0f };     // audio thread only
    int samplesUntilNext{ 0 };             // audio thread only: countdown to the next random hit
    int lastFileIndex{ -1 };   // audio thread only: which shelf place played last (-1 = none yet)
    juce::uint32 startCounter{ 0 };   // counts every start, to know which voice is oldest
    float fadeStep{ 0.0f };           // how much fadeGain drops per sample (5 ms fade)
    float volumeVariationDb{ 0.0f };   // audio thread only: +/- dB per hit, 0 = off
    float pitchVariationSemitones{ 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OneShotSlot)
};