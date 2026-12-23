// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "StandaloneDisplay.hpp"
#include "StandaloneWindow.h"
#include "core/AppFolders.h"
#include "core/Identity.hpp"
#include "core/ProjectManager.h"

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
		lend(*holder, *settings, commandLine);
		if (juce::Desktop::getInstance().getDisplays().displays.isEmpty())
		{
			headless = std::move(holder);
			return;
		}
		const auto colour = juce::LookAndFeel::getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
		window = std::make_unique<StandaloneWindow>(getApplicationName(), colour, std::move(holder));
		window->setVisible(true);
		standaloneDisplay::restore(*window, *settings);
	}

	void systemRequestedQuit() override
	{
		if (window != nullptr)
			window->closeButtonPressed();
		else
		{
			if (headless != nullptr)
				headless->savePluginState();
			quit();
		}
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
	// The application owns the audio device, whose Xruns are those of the driver, and keeps the project; it may be started with one.
	static void lend(juce::StandalonePluginHolder &holder, juce::PropertySet &settings, const juce::String &commandLine)
	{
		auto *synth = dynamic_cast<GrmMonolithAudioProcessor *>(holder.processor.get());
		if (synth == nullptr)
			return;
		synth->loadGauge().driverCount = [&devices = holder.deviceManager] { return devices.getXRunCount(); };
		holder.deviceManager.removeMidiInputDeviceCallback({}, &holder.player); // it would mix the controllers together
		synth->runAlone(holder.deviceManager, settings);
		if (const auto path = commandLine.unquoted(); juce::File::isAbsolutePath(path) && juce::File(path).existsAsFile())
			synth->standalone()->project.open(juce::File(path));
	}

	juce::ApplicationProperties properties;
	std::unique_ptr<StandaloneWindow> window;
	std::unique_ptr<juce::StandalonePluginHolder> headless;
};

JUCE_CREATE_APPLICATION_DEFINE(StandaloneApp)
