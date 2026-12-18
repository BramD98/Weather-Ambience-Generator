/*
  ==============================================================================

    SampleLoader.cpp
    Created: 5 Dec 2026 3:42:14pm
    Author:  bramd

  ==============================================================================
*/

#include "SampleLoader.h"

SampleLoader::SampleLoader() : juce::Thread("Sample Loader")
{
    formatManager.registerBasicFormats();
    startThread();
}
SampleLoader::~SampleLoader()
{
    stopThread(2000);
}

bool SampleLoader::loadFile(const juce::File& file, SampleMailbox& mailbox, double targetSampleRate)
{
    mailbox.setSourceFile(file);
    ++pendingJobs;

    {
        const juce::ScopedLock lock(jobLock);
        jobs.push_back({ file, &mailbox, targetSampleRate });
    }

    notify();
    return true;
}

void SampleLoader::run()
{
    while (!threadShouldExit())
    {
        LoadJob job;
        bool hasJob = false;

        {
            const juce::ScopedLock lock(jobLock);

            if (!jobs.empty())
            {
                job = jobs.front();
                jobs.pop_front();
                hasJob = true;
            }
        }

        if (hasJob)
        {
            loadNow(job);
            --pendingJobs;
        }
        else
        {
            wait(500);
        }

        freeUnusedSamples();
    }
}

bool SampleLoader::readAndResample(const juce::File& file, double targetSampleRate, juce::AudioBuffer<float>& outBuffer)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));

    if (reader == nullptr)
    {
        DBG("Can't read audio file: " + file.getFullPathName());
        return false;
    }

    const int numChannels = static_cast<int>(reader->numChannels);
    const int sourceLength = static_cast<int>(reader->lengthInSamples);

    juce::AudioBuffer<float> sourceBuffer(numChannels, sourceLength);
    const int chunkSize = 65536;

    for (int start = 0; start < sourceLength; start += chunkSize)
    {
        if (threadShouldExit())
            return false;

        const int numToRead = juce::jmin(chunkSize, sourceLength - start);
        reader->read(&sourceBuffer, start, numToRead, start, true, true);
    }

    // Same rate: no resampling needed
    if (std::abs(reader->sampleRate - targetSampleRate) < 0.1)
    {
        outBuffer = std::move(sourceBuffer);
        return true;
    }

    // Input samples per output sample. 44100 -> 48000 gives 0.919
    const double speedRatio = reader->sampleRate / targetSampleRate;
    const int outLength = static_cast<int>(sourceLength / speedRatio);

    outBuffer.setSize(numChannels, outLength);

    for (int channel = 0; channel < numChannels; ++channel)
    {
        if (threadShouldExit())
            return false;
        juce::LagrangeInterpolator interpolator;
        interpolator.process(speedRatio,
            sourceBuffer.getReadPointer(channel),
            outBuffer.getWritePointer(channel),
            outLength,
            sourceLength,
            0);
    }

    return true;
}

void SampleLoader::freeUnusedSamples()
{
    for (int i = allSamples.size() - 1; i >= 0; --i)
    {
        if (allSamples.getObjectPointerUnchecked(i)->getReferenceCount() == 1)
            allSamples.remove(i);
    }
  // DBG("Samples in memory: " + juce::String(allSamples.size()));
}

void SampleLoader::loadNow(const LoadJob& job)
{
    juce::AudioBuffer<float> buffer;

    if (!readAndResample(job.file, job.sampleRate, buffer))
        return;
    // An empty file makes no sound: don't hand it to anyone
    if (buffer.getNumSamples() == 0 || buffer.getNumChannels() == 0)
        return;

    LoadedSample::Ptr sample = new LoadedSample(std::move(buffer));
    allSamples.add(sample);
    job.mailbox->post(sample);
}
