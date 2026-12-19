// ============================================================================
// FileLoader.h
// ============================================================================
#pragma once

#include <JuceHeader.h>
#include "AudioSamplePlayer.h"
#include <map>
#include <memory>
#include "AmbienceSlot.h"
#include "OneShotSlot.h"

class FileLoader : public juce::Component
{
public:
    FileLoader();
    ~FileLoader() override;

    void registerSlot(const juce::String& name, AmbienceSlot* slot);
    void registerOneShotSlot(const juce::String& name, OneShotSlot* slot);
    std::function<bool(OneShotSlot&, const juce::File&)> onLoadOneShotFolder;
    std::function<bool(AmbienceSlot&, const juce::File&)> onLoadFolder;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Register a sample player with a name
    void registerPlayer(const juce::String& name, AudioSamplePlayer* player);

    bool loadFileForPlayer(const juce::String& playerName, const juce::File& file);
    std::function<bool(AudioSamplePlayer&, const juce::File&)> onLoadFile;


private:
    juce::TextButton loadFilesButton;
  
    juce::TextEditor sampleList;

    std::map<juce::String, AudioSamplePlayer*> samplePlayers;
 
    void updateSampleList();
    void showLoadFilesMenu();
    void openFileChooserForPlayer(const juce::String& playerName);
    std::map<juce::String, AmbienceSlot*> slots;
    std::map<juce::String, OneShotSlot*> oneShotSlots;
    void openFolderChooserForSlot(const juce::String& slotName);
    bool loadFolderForSlot(const juce::String& slotName, const juce::File& folder);


    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FileLoader)
};