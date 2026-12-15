/*
  ==============================================================================

    SamplePlayer.cpp
    Created: 2 Nov 2025 10:57:22am
    Author:  bramd

  ==============================================================================
*/

#include "AudioSamplePlayer.h"

AudioSamplePlayer::AudioSamplePlayer()
{
    
}

void AudioSamplePlayer::prepareSamplePlayer(double sampleRate, int samplesPerBlock)
{
    gainSmoother.reset(sampleRate, 0.05);
    currentSampleRate = sampleRate;
}



void AudioSamplePlayer::passSampleToBuffer(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    
    if (shouldTrigger.load())
    {
        shouldTrigger.store(false);  
        position = 0;     
        isPlaying = true; 
    }

    if (randomTriggerEnabled.load() && isLoaded)
    {
        samplesSinceLastTrigger += numSamples;

        if (samplesSinceLastTrigger >= samplesToNextTrigger)
        {
            
            position = 0;
            isPlaying = true;
            scheduleNextRandomTrigger();
        }
    }

   
    const juce::ScopedLock lock(bufferLock); // Lock for entire buffer reading operation

    LoadedSample* sample = currentSoundSample.get();

    if (sample == nullptr || !isLoaded || !isPlaying)
        return;

    const juce::AudioBuffer<float>& buffer = sample->buffer;
    // How many samples (columns) the loaded file has
    const int bufferLength = buffer.getNumSamples();

    // How many channels (rows) the loaded file has: 1 = mono, 2 = stereo
    const int numSourceChannels = buffer.getNumChannels();

    // How many channels (rows) the output to the speakers has: 2 for stereo
    const int numOutputChannels = outputBuffer.getNumChannels();

    // Nothing to play if the file is empty or has no channels at all
    if (bufferLength == 0 || numSourceChannels == 0)
    {
        return;
    }

    // Loops only: on the first start, jump to a random spot in the file
    if (loopMode && needsRandomStart.exchange(false))
    {
        position = random.nextInt(bufferLength);
    }

    // Go through every sample (column) the audio block asks for, for example 512
    for (int i = 0; i < numSamples; ++i)
    {
        // Did we reach the end of the file?
        if (position >= bufferLength)
        {
            if (loopMode)
            {
                // Loop: start again at the beginning
                position = 0;
            }
            else
            {
                // One-shot: stop playing, rewind for next time, and leave
                isPlaying = false;
                position = 0;
                return;
            }
        }

        // The smoothed volume for this one sample (moves a tiny bit each sample)
        const float g = gainSmoother.getNextValue();

        // For each speaker channel: 0 = left, 1 = right
        for (int channel = 0; channel < numOutputChannels; ++channel)
        {
            // First choice: read the same channel from the file (left from left, right from right)
            int sourceChannel = channel;

            // Does the file NOT have this channel? (a mono file has no channel 1)
            if (sourceChannel >= numSourceChannels)
                sourceChannel = numSourceChannels - 1;   // then use the file's last channel (mono: channel 0)

            // Read the sample from the file and apply the volume
            float sample = buffer.getSample(sourceChannel, position) * g;

            // Add it to the speaker channel (add, because other slots play into the same output)
            outputBuffer.addSample(channel, startSample + i, sample);
        }

        // Move on to the next sample in the file
        ++position;
    }
}
bool AudioSamplePlayer::loadBuffer(LoadedSample::Ptr newSample, double newSourceSampleRate)
{
    if (newSample == nullptr
        || newSample->buffer.getNumSamples() == 0
        || newSample->buffer.getNumChannels() == 0)
        return false;

    {
        const juce::ScopedLock lock(bufferLock);
        currentSoundSample = newSample;
        sourceSampleRate = newSourceSampleRate;
    }

    isLoaded.store(true);
    needsRandomStart.store(true);
    DBG("Buffer loaded: " + juce::String(currentSoundSample->buffer.getNumChannels()) + " channels, " +
        juce::String(currentSoundSample->buffer.getNumSamples()) + " samples");

    return true;
}

void AudioSamplePlayer::setLoopMode(bool shouldLoop)
{
    loopMode = shouldLoop;  
}

bool AudioSamplePlayer::isLooping() const
{
    return loopMode;
}



void AudioSamplePlayer::trigger()
{
    
    if (isLoaded)
    {
        shouldTrigger.store(true);  
    }
}

void AudioSamplePlayer::start()
{
    
    isPlaying = true;  
}

void AudioSamplePlayer::stop()
{
    
    isPlaying = false;
}

void AudioSamplePlayer::setGain(float newGain)
{
    
    gainSmoother.setTargetValue(juce::jmax(0.0f, newGain));
}



void AudioSamplePlayer::setRandomTriggerEnabled(bool enabled)
{
    
    bool wasEnabled = randomTriggerEnabled.load();
    randomTriggerEnabled.store(enabled);  

    
    if (enabled && !wasEnabled)
    {
        scheduleNextRandomTrigger();
    }
}

void AudioSamplePlayer::setRandomTriggerInterval(float minSeconds, float maxSeconds)
{
   
    if (minSeconds < 0.1f) minSeconds = 0.1f;
    if (maxSeconds < minSeconds) maxSeconds = minSeconds;

    float oldMin = minRandomInterval.load();
    float oldMax = maxRandomInterval.load();

    minRandomInterval.store(minSeconds);  
    maxRandomInterval.store(maxSeconds);  

    
    if (randomTriggerEnabled.load() && (oldMin != minSeconds || oldMax != maxSeconds))
    {
        scheduleNextRandomTrigger();
    }
}

bool AudioSamplePlayer::isRandomTriggerEnabled() const
{
    return randomTriggerEnabled.load();
}

void AudioSamplePlayer::getRandomTriggerInterval(float& minSeconds, float& maxSeconds) const
{
    minSeconds = minRandomInterval.load();
    maxSeconds = maxRandomInterval.load();
}

void AudioSamplePlayer::scheduleNextRandomTrigger()
{
    
    float minSec = minRandomInterval.load();
    float maxSec = maxRandomInterval.load();

    float intervalSeconds = minSec + random.nextFloat() * (maxSec - minSec);
    samplesToNextTrigger = intervalSeconds * currentSampleRate;
    samplesSinceLastTrigger = 0.0;
}

void AudioSamplePlayer::rewind()
{
    position = 0;
}

bool AudioSamplePlayer::getIsPlaying() const
{
    return isPlaying;  
}

void AudioSamplePlayer::clear()
{
    if (currentSoundSample)
    {
        currentSoundSample->buffer.clear();
        currentSoundSample = nullptr;
    }
    position = 0;
    isLoaded = false;
    isPlaying = false;
    sourceSampleRate = 0.0;
    randomTriggerEnabled.store(false);
    samplesSinceLastTrigger = 0.0;
    samplesToNextTrigger = 0.0;
}

bool AudioSamplePlayer::isSilent() const
{
    return gainSmoother.getTargetValue() == 0.0f && !gainSmoother.isSmoothing();
}
