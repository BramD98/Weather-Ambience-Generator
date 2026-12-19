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
}



void AudioSamplePlayer::passSampleToBuffer(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    // A new sound waiting in the mailbox? Then it becomes the current one,
    // and we start it at a random spot (so loops don't all start at 0 together)
    if (mailbox.tryCollect(currentSoundSample))
        needsRandomStart = true;

    LoadedSample* sample = currentSoundSample.get();

    if (sample == nullptr || !isPlaying)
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
        return;

    // New sound: jump to a random spot in the file
    if (needsRandomStart)
    {
        needsRandomStart = false;
        position = random.nextInt(bufferLength);
    }

    // Go through every sample (column) the audio block asks for, for example 512
    for (int i = 0; i < numSamples; ++i)
    {
        // End of the file? Loop: start again at the beginning
        if (position >= bufferLength)
            position = 0;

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


bool AudioSamplePlayer::getIsPlaying() const
{
    return isPlaying;  
}

bool AudioSamplePlayer::isSilent() const
{
    return gainSmoother.getTargetValue() == 0.0f && !gainSmoother.isSmoothing();
}
