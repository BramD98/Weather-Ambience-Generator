// ============================================================================
// FileLoader.h
// ============================================================================
#pragma once

#include <JuceHeader.h>
#include "AudioSamplePlayer.h"
#include <map>
#include <memory>

class FileLoader : public juce::Component
{
public:
    FileLoader();
    ~FileLoader() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Register a sample player with a name
    void registerPlayer(const juce::String& name, AudioSamplePlayer* player);

    bool loadFileForPlayer(const juce::String& playerName, const juce::File& file);
    std::function<bool(AudioSamplePlayer&, const juce::File&)> onLoadFile;


private:
    juce::TextButton loadFilesButton;
  
    juce::TextEditor sampleList;
    std::map<juce::String, juce::String> loadedFiles;

    std::map<juce::String, AudioSamplePlayer*> samplePlayers;
 
    void updateSampleList();
    void showLoadFilesMenu();
    void openFileChooserForPlayer(const juce::String& playerName);


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FileLoader)
};