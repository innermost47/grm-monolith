// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <memory>

// Asks the artist for a file, or a folder, in the window that the system has for it. Refused, nothing is called.
class FileQuestion
{
public:
	enum class For { Opening, Saving, Folder };
	using Then = std::function<void(const juce::File &)>;
	void ask(For what, const juce::String &title, const juce::File &first, const juce::String &pattern, Then then);

	// A test has no hand for that window: it answers here, with no file to refuse.
	static inline std::function<juce::File(For, const juce::File &first)> answer;

private:
	std::unique_ptr<juce::FileChooser> chooser;
};
