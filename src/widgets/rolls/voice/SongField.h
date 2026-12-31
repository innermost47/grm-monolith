// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>

// Where a whole song is written or pasted: a line of text, a line of the song.
class SongField final : public juce::TextEditor
{
public:
	SongField();
	void begin(const juce::StringArray &lines, int line); // the caret at the end of that one
	std::function<void(const juce::StringArray &lines)> onWrite; // once
	std::function<void()> onAway; // nothing is written

	bool keyPressed(const juce::KeyPress &key) override;
	void focusLost(FocusChangeType cause) override;
	void finish(); // what is written is kept

private:
	bool open = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongField)
};
