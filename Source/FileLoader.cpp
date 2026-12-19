// ============================================================================
// FileLoader.cpp
// ============================================================================
#include "FileLoader.h"
static const juce::StringArray loopCategories{
	"Wind", "Rain", "Fire", "City", "Water"
};

static const juce::StringArray loopIntensities{
	"Calm", "Mid", "Heavy"
};

static const juce::StringArray oneShotCategories{
	"Thunder", "Earthquake", "Beast"
};

FileLoader::FileLoader()
{
	loadFilesButton.setButtonText("Load Audio Files");
	loadFilesButton.onClick = [this] { showLoadFilesMenu();  };
	addAndMakeVisible(loadFilesButton);

	sampleList.setMultiLine(true);
	sampleList.setReadOnly(true);
	sampleList.setScrollbarsShown(true);
	sampleList.setCaretVisible(false);
	sampleList.setPopupMenuEnabled(false);
	sampleList.setJustification(juce::Justification::topLeft);


	sampleList.setColour(juce::TextEditor::textColourId, juce::Colours::white);
	sampleList.setColour(juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
	sampleList.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);

	addAndMakeVisible(sampleList);

	updateSampleList();
}

FileLoader::~FileLoader()
{
}

void FileLoader::registerSlot(const juce::String& name, AmbienceSlot* slot)
{
	if (slot != nullptr)
		slots[name] = slot;
}

void FileLoader::paint(juce::Graphics& g)
{
	auto bounds = getLocalBounds().toFloat();


	juce::Path outerPath;
	outerPath.addRoundedRectangle(bounds, 8.0f);

	juce::DropShadow shadow(
		juce::Colour(0xFF000000).withAlpha(0.6f),
		8,
		{ 0, 2 }
	);
	shadow.drawForPath(g, outerPath);


	juce::ColourGradient bg(
		juce::Colour(0xFF1A1A2E), bounds.getX(), bounds.getY(),
		juce::Colour(0xFF16213E), bounds.getX(), bounds.getBottom(),
		false
	);
	g.setGradientFill(bg);
	g.fillRoundedRectangle(bounds, 8.0f);


	juce::ColourGradient innerGlow(
		juce::Colour(0xFF4FCFFF).withAlpha(0.15f),
		bounds.getCentreX(), bounds.getY(),
		juce::Colours::transparentBlack,
		bounds.getCentreX(), bounds.getY() + 60.0f,
		false
	);
	g.setGradientFill(innerGlow);
	g.fillRoundedRectangle(bounds.reduced(1.0f), 7.0f);


	auto reflectionArea = bounds
		.removeFromTop(bounds.getHeight() * 0.3f)
		.reduced(8.0f, 4.0f);

	juce::ColourGradient reflection(
		juce::Colours::white.withAlpha(0.1f),
		reflectionArea.getCentreX(), reflectionArea.getY(),
		juce::Colours::transparentWhite,
		reflectionArea.getCentreX(), reflectionArea.getBottom(),
		false
	);
	g.setGradientFill(reflection);
	g.fillRoundedRectangle(reflectionArea, 4.0f);


	g.setColour(juce::Colours::white);


	auto titleBounds = getLocalBounds().removeFromTop(35).reduced(5);
	g.drawText("Sample Loader", titleBounds, juce::Justification::centred);


	g.setColour(juce::Colour(0xFF6FCFFF).withAlpha(0.6f));
	float lineY = titleBounds.getBottom() + 5.0f;
	g.drawLine(
		titleBounds.getX() + 10.0f,
		lineY,
		titleBounds.getRight() - 10.0f,
		lineY,
		2.0f
	);
}

void FileLoader::resized()
{
	auto bounds = getLocalBounds().reduced(10);


	const int titleHeight = 35;
	bounds.removeFromTop(titleHeight + 6);


	const int controlWidth = juce::jlimit(140, 180, bounds.getWidth() / 3);
	auto controlArea = bounds.removeFromLeft(controlWidth);
	auto statusArea = bounds;

	const int buttonHeight = 30;
	const int gap = (controlArea.getHeight() - buttonHeight) / 2;

	loadFilesButton.setBounds(
		controlArea.getX() + 4,
		controlArea.getY() + gap,
		controlArea.getWidth() - 8,
		buttonHeight
	);


	sampleList.setBounds(statusArea.reduced(6));

}

void FileLoader::registerPlayer(const juce::String& name, AudioSamplePlayer* player)
{
	if (player != nullptr)
	{
		samplePlayers[name] = player;
		updateSampleList();
	}
}
void FileLoader::registerOneShotSlot(const juce::String& name, OneShotSlot* slot)
{
	if (slot != nullptr)
	{
		oneShotSlots[name] = slot;
		updateSampleList();
	}
}

bool FileLoader::loadFileForPlayer(const juce::String& playerName, const juce::File& file)
{
	// Find the player
	auto it = samplePlayers.find(playerName);
	if (it == samplePlayers.end())
	{
		DBG("Player not found: " + playerName);
		return false;
	}

	// Check if file exists
	if (!file.existsAsFile())
	{
		DBG("File does not exist: " + file.getFullPathName());
		return false;
	}

	AudioSamplePlayer* player = it->second;

	if (onLoadFile == nullptr)
	{
		DBG("FileLoader: onLoadFile is not connected");
		return false;
	}

	if (!onLoadFile(*player, file))
	{
		DBG("Failed to load " + file.getFullPathName() + " for " + playerName);
		return false;
	}

	updateSampleList();
	return true;
}

void FileLoader::updateSampleList()
{
	juce::String text;

	// --- Loops first, ordered by category and intensity ---
	for (auto& category : loopCategories)
	{
		for (auto& intensity : loopIntensities)
		{
			juce::String playerName = intensity + " " + category; // matches the registration

			juce::String fileName = "_";
			auto it = samplePlayers.find(playerName);

			if (it != samplePlayers.end())
			{
				const auto& file = it->second->getMailbox().getSourceFile();

				if (file != juce::File{})
					fileName = file.getFileName();
			}

			text += playerName + " : " + fileName + "\n";
		}
	}

	// --- One Shots: one line per loaded file ---
	for (auto& category : oneShotCategories)
	{
		auto it = oneShotSlots.find(category);

		if (it == oneShotSlots.end() || it->second->getNumFiles() == 0)
		{
			text += category + " : _\n";
			continue;
		}

		OneShotSlot* slot = it->second;

		for (int i = 0; i < slot->getNumFiles(); ++i)
		{
			const auto& file = slot->getFileMailbox(i).getSourceFile();
			text += category + " " + juce::String(i + 1) + " : " + file.getFileName() + "\n";
		}
	}

	sampleList.setText(text, juce::dontSendNotification);
}

void FileLoader::showLoadFilesMenu()
{
	juce::PopupMenu menu;
	auto targets = std::make_shared<std::map<int, juce::String>>();
	auto folderTargets = std::make_shared<std::map<int, juce::String>>();
	int id = 1;

	// --- LOOPS ---
	juce::PopupMenu loopsMenu;

	for (auto& category : loopCategories) // "Wind", "Rain", etc.
	{
		juce::PopupMenu categoryMenu;

		for (auto& intensity : loopIntensities) // "Calm", "Mid", "Heavy"
		{
			// Match your player keys: "Calm Wind", "Mid Wind", etc.
			juce::String playerName = intensity + " " + category;
			categoryMenu.addItem(id, intensity);
			(*targets)[id] = playerName;
			++id;
		}

		categoryMenu.addSeparator();
		categoryMenu.addItem(id, "Load folder...");
		(*folderTargets)[id] = category;
		++id;

		loopsMenu.addSubMenu(category, categoryMenu);
	}

	// --- ONE SHOTS ---
	juce::PopupMenu oneShotsMenu;
	for (auto& category : oneShotCategories)
	{
		oneShotsMenu.addItem(id, category + " folder...");
		(*folderTargets)[id] = category;
		++id;
	}

	menu.addSubMenu("Loops", loopsMenu);
	menu.addSubMenu("One Shots", oneShotsMenu);

	// --- SHOW MENU ---
	menu.showMenuAsync(juce::PopupMenu::Options(),
		[this, targets, folderTargets](int result)
		{
			if (result == 0)
				return;

			auto fileIt = targets->find(result);
			if (fileIt != targets->end())
			{
				openFileChooserForPlayer(fileIt->second);
				return;
			}

			auto folderIt = folderTargets->find(result);
			if (folderIt != folderTargets->end())
				openFolderChooserForSlot(folderIt->second);
		});
}
void FileLoader::openFileChooserForPlayer(const juce::String& playerName)
{
	auto fileChooser = std::make_shared<juce::FileChooser>(
		"Select audio file for " + playerName,
		juce::File{},
		"*.wav; *.aif; *.aiff; *.flac"
	);

	auto chooserFlags = juce::FileBrowserComponent::openMode
		| juce::FileBrowserComponent::canSelectFiles;

	fileChooser->launchAsync(chooserFlags,
		[this, playerName, fileChooser](const juce::FileChooser& fc)
		{
			auto file = fc.getResult();
			if (file == juce::File{})
				return;

			loadFileForPlayer(playerName, file);
		});
}

void FileLoader::openFolderChooserForSlot(const juce::String& slotName)
{
	auto fileChooser = std::make_shared<juce::FileChooser>("Select a folder for " + slotName);

	auto chooserFlags = juce::FileBrowserComponent::openMode
		| juce::FileBrowserComponent::canSelectDirectories;

	fileChooser->launchAsync(chooserFlags,
		[this, slotName, fileChooser](const juce::FileChooser& fc)
		{
			auto folder = fc.getResult();
			if (folder == juce::File{})
				return;

			loadFolderForSlot(slotName, folder);
		});
}

bool FileLoader::loadFolderForSlot(const juce::String& slotName, const juce::File& folder)
{
	// One-shot slot with this name? Load the folder into it
	auto oneShotIt = oneShotSlots.find(slotName);

	if (oneShotIt != oneShotSlots.end())
	{
		if (onLoadOneShotFolder == nullptr || !onLoadOneShotFolder(*oneShotIt->second, folder))
			return false;

		updateSampleList();
		return true;
	}

	auto it = slots.find(slotName);

	if (it == slots.end())
	{
		DBG("Slot not found: " + slotName);
		return false;
	}

	if (onLoadFolder == nullptr)
	{
		DBG("FileLoader: onLoadFolder is not connected");
		return false;
	}

	if (!onLoadFolder(*it->second, folder))
		return false;

	updateSampleList();
	return true;
}
