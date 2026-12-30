// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <mutex>
#include <optional>
#include <string>
#include "models/projects/Release.hpp"

// Asks GitHub, once per host process and on its own thread, for the plugin's latest release (as GRM Hand Pan and
// GRM Guitar do). A newer one the player has not chosen to skip is handed once to the first editor that takes it.
// Shared by every instance (juce::SharedResourcePointer). Offline, it says nothing.
class UpdateChecker : private juce::Thread
{
public:
	UpdateChecker();
	~UpdateChecker() override;

	// The newer release found, once (nothing while the check runs, nothing after it was taken).
	std::optional<instrument::Release> take();
	// "Do not ask the artist again for this version", remembered in the plugin's settings for every project.
	void skip(const std::string &version);

	static std::string currentVersion();

private:
	void run() override;
	static juce::PropertiesFile::Options settings();

	std::mutex lock;
	std::optional<instrument::Release> found;
	std::atomic<bool> ready{false};

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(UpdateChecker)
};
