/*
  ==============================================================================

	This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/


#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
WeatherAmbienceGeneratorAudioProcessorEditor::WeatherAmbienceGeneratorAudioProcessorEditor(WeatherAmbienceGeneratorAudioProcessor& p)
	: AudioProcessorEditor(&p), audioProcessor(p)
{

	rotaryRingImg = juce::ImageFileFormat::loadFrom(BinaryData::RotaryRing_png, BinaryData::RotaryRing_pngSize);
	rotaryKnobImg = juce::ImageFileFormat::loadFrom(BinaryData::RotaryKnob_png, BinaryData::RotaryKnob_pngSize);
	textBoxImg = juce::ImageFileFormat::loadFrom(BinaryData::textBoxImg_png, BinaryData::textBoxImg_pngSize);
	backgroundImg = juce::ImageFileFormat::loadFrom(BinaryData::Background_png, BinaryData::Background_pngSize);
	openWindowImg = juce::ImageFileFormat::loadFrom(BinaryData::Window_Open_png, BinaryData::Window_Open_pngSize);
	closedWindowImg = juce::ImageFileFormat::loadFrom(BinaryData::Window_Closed_png, BinaryData::Window_Closed_pngSize);
	mainLNF.setRotaryKnobImages(rotaryRingImg, rotaryKnobImg, textBoxImg);
	insideToggle.setImages(openWindowImg, closedWindowImg);
	setLookAndFeel(&mainLNF);
	
	

	
	//Weather Fetcher
	weatherFetcherComponent.setLookAndFeel(&mainLNF);
	addAndMakeVisible(weatherFetcherComponent);
	weatherFetcherComponent.setWeatherManager(audioProcessor.getWeatherManager());
	weatherFetcherComponent.onWeatherFetched = [this](const WeatherManager::WeatherData& data)
		{
			audioProcessor.updateWeatherParameters(data);
		};
	
	for (int i{ 0 }; i < amountOfAmbSlots; ++i)
	{
		auto loop = std::make_unique<LoopComponent>("Ambience " + juce::String(i + 1));
		addAndMakeVisible(*loop);
		loop->setIntensityAttachment(audioProcessor.apvts, MakeID("amb", i, "intensity"));
		loop->setGainAttachment(audioProcessor.apvts, MakeID("amb", i, "volume"));
		loopComponents.push_back(std::move(loop));
	}
	
	fileLoader.setLookAndFeel(&mainLNF);
	addAndMakeVisible(fileLoader);
	registerFileLoaderPlayers();
	fileLoader.onLoadFile = [this](AudioSamplePlayer& player, const juce::File& file)
		{
			return audioProcessor.loadFileIntoPlayer(player, file);
		};
	fileLoader.onLoadFolder = [this](AmbienceSlot& slot, const juce::File& folder)
		{
			return audioProcessor.loadFolderIntoSlot(slot, folder);
		};
	fileLoader.onLoadOneShotFolder = [this](OneShotSlot& slot, const juce::File& folder)
		{
			return audioProcessor.loadFolderIntoOneShotSlot(slot, folder);
		};

	for (int i{ 0 }; i < amountOfOneShotSlots; ++i)
	{
		auto oneShot = std::make_unique<TriggerComponent>("Oneshot " + juce::String(i + 1));
		addAndMakeVisible(*oneShot);
		oneShot->setSlot(&audioProcessor.oneShots[i]);
		oneShot->setRandomToggleAttachment(audioProcessor.apvts, MakeID("os",i,"random"));
		oneShot->setMinIntervalAttachment(audioProcessor.apvts, MakeID("os", i, "minInterval"));
		oneShot->setMaxIntervalAttachment(audioProcessor.apvts, MakeID("os", i, "maxInterval"));
		oneShot->setGainAttachment(audioProcessor.apvts, MakeID("os", i, "volume"));
		oneShotComponents.push_back(std::move(oneShot));
	}

	insideToggle.attachToParameter(audioProcessor.apvts, lowpassToggleParamID.getParamID());
	addAndMakeVisible(insideToggle);

	loadingLabel.setText("Loading...", juce::dontSendNotification);
	loadingLabel.setJustificationType(juce::Justification::centredRight);
	loadingLabel.setColour(juce::Label::textColourId, juce::Colours::white);
	addChildComponent(loadingLabel);
	startTimerHz(10);

	setSize(1500, 1000);
	
}

WeatherAmbienceGeneratorAudioProcessorEditor::~WeatherAmbienceGeneratorAudioProcessorEditor()
{
	stopTimer();
	setLookAndFeel(nullptr);
	fileLoader.setLookAndFeel(nullptr);
	weatherFetcherComponent.setLookAndFeel(nullptr);
}

//==============================================================================
void WeatherAmbienceGeneratorAudioProcessorEditor::paint(juce::Graphics& g)
{
	// Draw background image stretched to fill entire component
	if (backgroundImg.isValid())
	{
		g.drawImage(backgroundImg, getLocalBounds().toFloat());
	}
	else
	{
		// Fallback if image doesn't load
		g.fillAll(getLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId));
	}

	g.setColour(juce::Colours::white);
	g.setFont(juce::FontOptions(15.0f));
}

void WeatherAmbienceGeneratorAudioProcessorEditor::resized()
{
	auto area = getLocalBounds().reduced(20);
	const int totalHeight = area.getHeight();
	const int totalWidth = area.getWidth();

	// ================= TITLE =================
	const int titleHeight = 96;
	auto titleArea = area.removeFromTop(titleHeight);
	titleLabel.setBounds(titleArea);
	loadingLabel.setBounds(titleArea.withTrimmedLeft(titleArea.getWidth() - 200));

	// ================= LOOP PANELS (1 row) =================
	const int loopHeight = totalHeight * 0.32f;
	const int numLoops = amountOfAmbSlots;
	const int padding = 10;

	auto topRow = area.removeFromTop(loopHeight);

	const int totalPadding = padding * (numLoops - 1);
	const int loopWidth = (topRow.getWidth() - totalPadding) / numLoops;

	for (auto& loop : loopComponents)
	{
		loop->setBounds(topRow.removeFromLeft(loopWidth));
		topRow.removeFromLeft(padding);
	}

	// ================= ONE-SHOT PANELS (2 rows of 4) =================
	const int fileLoaderHeight = totalHeight * 0.20f;
	const int perRow = 4;
	const int gap = 10;

	// What's left between the loop panels and the bottom part
	auto triggerArea = area.withTrimmedBottom(fileLoaderHeight).reduced(0, gap);
	const int triggerWidth = (triggerArea.getWidth() - gap * (perRow - 1)) / perRow;
	const int triggerHeight = (triggerArea.getHeight() - gap) / 2;

	for (int i{ 0 }; i < amountOfOneShotSlots; ++i)
	{
		const int column = i % perRow;   // 0 1 2 3 0 1 2 3
		const int row = i / perRow;      // 0 0 0 0 1 1 1 1

		const int x = triggerArea.getX() + column * (triggerWidth + gap);
		const int y = triggerArea.getY() + row * (triggerHeight + gap);

		oneShotComponents[i]->setBounds(x, y, triggerWidth, triggerHeight);
	}

	// ================= BOTTOM: FILES, INSIDE TOGGLE, WEATHER =================
	auto bottomArea = getLocalBounds().reduced(20);
	bottomArea.removeFromTop(totalHeight - fileLoaderHeight);

	const int bottomPadding = 15;

	auto fileLoaderArea = bottomArea.removeFromLeft(totalWidth * 0.40f);
	bottomArea.removeFromLeft(bottomPadding);

	auto insideToggleArea = bottomArea.removeFromLeft(totalWidth * 0.20f);
	bottomArea.removeFromLeft(bottomPadding);

	auto weatherArea = bottomArea; // remaining space (right)

	fileLoader.setBounds(fileLoaderArea.reduced(10));
	weatherFetcherComponent.setBounds(weatherArea.reduced(10));

	// Square toggle, centred in its area
	insideToggle.setBounds(
		insideToggleArea.withSizeKeepingCentre(
			insideToggleArea.getHeight(),
			insideToggleArea.getHeight()));
}

void WeatherAmbienceGeneratorAudioProcessorEditor::registerFileLoaderPlayers()
{
	fileLoader.registerPlayer("Calm Wind", &audioProcessor.ambiences[0].getLayer(0));
	fileLoader.registerPlayer("Mid Wind", &audioProcessor.ambiences[0].getLayer(1));
	fileLoader.registerPlayer("Heavy Wind", &audioProcessor.ambiences[0].getLayer(2));

	fileLoader.registerPlayer("Calm Rain", &audioProcessor.ambiences[1].getLayer(0));
	fileLoader.registerPlayer("Mid Rain", &audioProcessor.ambiences[1].getLayer(1));
	fileLoader.registerPlayer("Heavy Rain", &audioProcessor.ambiences[1].getLayer(2));

	fileLoader.registerPlayer("Calm Fire", &audioProcessor.ambiences[2].getLayer(0));
	fileLoader.registerPlayer("Mid Fire", &audioProcessor.ambiences[2].getLayer(1));
	fileLoader.registerPlayer("Heavy Fire", &audioProcessor.ambiences[2].getLayer(2));

	fileLoader.registerPlayer("Calm City", &audioProcessor.ambiences[3].getLayer(0));
	fileLoader.registerPlayer("Mid City", &audioProcessor.ambiences[3].getLayer(1));
	fileLoader.registerPlayer("Heavy City", &audioProcessor.ambiences[3].getLayer(2));

	fileLoader.registerPlayer("Calm Water", &audioProcessor.ambiences[4].getLayer(0));
	fileLoader.registerPlayer("Mid Water", &audioProcessor.ambiences[4].getLayer(1));
	fileLoader.registerPlayer("Heavy Water", &audioProcessor.ambiences[4].getLayer(2));

	fileLoader.registerOneShotSlot("Thunder", &audioProcessor.oneShots[0]);
	fileLoader.registerOneShotSlot("Earthquake", &audioProcessor.oneShots[1]);
	fileLoader.registerOneShotSlot("Beast", &audioProcessor.oneShots[2]);

	fileLoader.registerSlot("Wind", &audioProcessor.ambiences[0]);
	fileLoader.registerSlot("Rain", &audioProcessor.ambiences[1]);
	fileLoader.registerSlot("Fire", &audioProcessor.ambiences[2]);
	fileLoader.registerSlot("City", &audioProcessor.ambiences[3]);
	fileLoader.registerSlot("Water", &audioProcessor.ambiences[4]);
}

void WeatherAmbienceGeneratorAudioProcessorEditor::timerCallback()
{
	loadingLabel.setVisible(audioProcessor.isLoadingSamples());
}



