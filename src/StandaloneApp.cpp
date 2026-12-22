// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "StandaloneWindow.h"
#include "StandaloneDisplay.hpp"

// Keep JUCE's settings location and route both the window close button and system quit through the editor.
class StandaloneApp final : public juce::JUCEApplication
{
public:
	const juce::String getApplicationName() override { return juce::CharPointer_UTF8(JucePlugin_Name); }
	const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }

	void initialise(const juce::String &) override
	{
		juce::PropertiesFile::Options options;
		options.applicationName = getApplicationName();
		options.filenameSuffix = ".settings";
		options.osxLibrarySubFolder = "Application Support";
#if JUCE_LINUX || JUCE_BSD
		options.folderName = "~/.config";
#endif
		properties.setStorageParameters(options);
		auto *settings = properties.getUserSettings();
		if (juce::Desktop::getInstance().getDisplays().displays.isEmpty())
		{
			headless = std::make_unique<juce::StandalonePluginHolder>(settings, false);
			watchDriver(*headless);
			return;
		}
		const auto colour = juce::LookAndFeel::getDefaultLookAndFeel().findColour(juce::ResizableWindow::backgroundColourId);
		window = std::make_unique<StandaloneWindow>(getApplicationName(), colour, settings, false);
		watchDriver(*window->pluginHolder);
		window->setVisible(true);
		if (settings != nullptr)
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
	// The application owns the audio device: its Xruns are those of the driver.
	static void watchDriver(juce::StandalonePluginHolder &holder)
	{
		if (auto *synth = dynamic_cast<GrmMonolithAudioProcessor *>(holder.processor.get()))
			synth->loadGauge().driverCount = [&devices = holder.deviceManager] { return devices.getXRunCount(); };
	}

	juce::ApplicationProperties properties;
	std::unique_ptr<StandaloneWindow> window;
	std::unique_ptr<juce::StandalonePluginHolder> headless;
};

JUCE_CREATE_APPLICATION_DEFINE(StandaloneApp)
