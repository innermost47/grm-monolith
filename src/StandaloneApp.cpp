// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "StandaloneDisplay.hpp"
#include "StandaloneWindow.h"
#include "core/projects/AppFolders.h"
#include "core/projects/Identity.hpp"
#include "core/projects/ProjectManager.h"

// Keep JUCE's settings location and route both the window close button and system quit through the editor.
class StandaloneApp final : public juce::JUCEApplication
{
public:
	const juce::String getApplicationName() override { return juce::CharPointer_UTF8(JucePlugin_Name); }
	const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }

	void initialise(const juce::String &commandLine) override
	{
		juce::PropertiesFile::Options options;
		options.applicationName = getApplicationName();
		options.filenameSuffix = ".settings";
		options.osxLibrarySubFolder = "Application Support";
#if JUCE_LINUX || JUCE_BSD
		options.folderName = "~/.config";
#endif
		auto former = options;
		former.applicationName = instrument::identity::FORMER_NAME;
		instrument::AppFolders::bringOver();
		instrument::AppFolders::bringFile(former.getDefaultFile(), options.getDefaultFile());
		properties.setStorageParameters(options);
		auto *settings = properties.getUserSettings();
		auto holder = std::make_unique<juce::StandalonePluginHolder>(settings, false);
		lend(*holder, *settings);
		const auto given = commandLine.unquoted();
		const auto project = juce::File::isAbsolutePath(given) && juce::File(given).existsAsFile() ? juce::File(given) : juce::File();
		if (juce::Desktop::getInstance().getDisplays().displays.isEmpty())
		{
			headless = std::move(holder);
			if (auto *alone = session(); alone != nullptr && project != juce::File())
				alone->project.open(project);
			return;
		}
		const auto colour = juce::LookAndFeel::getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
		window = std::make_unique<StandaloneWindow>(getApplicationName(), colour, std::move(holder));
		window->setVisible(true);
		standaloneDisplay::restore(*window, *settings);
		// Asked of the window: what the last session left unsaved is not lost without a word.
		if (auto *editor = dynamic_cast<GrmMonolithPluginEditor *>(window->getAudioProcessor()->getActiveEditor()); editor != nullptr && project != juce::File())
			editor->openProject(project);
	}

	// The system may not wait for the answer to a question: the session is kept first.
	void systemRequestedQuit() override
	{
		if (auto *alone = session())
			alone->project.keep();
		if (window != nullptr)
			window->closeButtonPressed();
		else
			quit();
	}

	void shutdown() override
	{
		if (window != nullptr)
			if (auto *settings = properties.getUserSettings())
				standaloneDisplay::save(*window, *settings);
		window.reset();
		headless.reset();
		properties.saveIfNeeded();
	}

private:
	instrument::StandaloneSession *session()
	{
		auto *processor = window != nullptr ? window->getAudioProcessor() : headless != nullptr ? headless->processor.get() : nullptr;
		auto *synth = dynamic_cast<GrmMonolithAudioProcessor *>(processor);
		return synth != nullptr ? synth->standalone() : nullptr;
	}

	// The application owns the audio device, whose Xruns are those of the driver, and keeps the project.
	static void lend(juce::StandalonePluginHolder &holder, juce::PropertySet &settings)
	{
		auto *synth = dynamic_cast<GrmMonolithAudioProcessor *>(holder.processor.get());
		if (synth == nullptr)
			return;
		synth->loadGauge().driverCount = [&devices = holder.deviceManager] { return devices.getXRunCount(); };
		holder.deviceManager.removeMidiInputDeviceCallback({}, &holder.player); // it would mix the controllers together
		synth->runAlone(holder.deviceManager, settings, instrument::LinkClock::create());
		// Monolith gates the raw inputs before both monitoring and sympathy. JUCE need not add its warning bar.
		holder.getMuteInputValue().setValue(false);
	}

	juce::ApplicationProperties properties;
	std::unique_ptr<StandaloneWindow> window;
	std::unique_ptr<juce::StandalonePluginHolder> headless;
};

JUCE_CREATE_APPLICATION_DEFINE(StandaloneApp)
