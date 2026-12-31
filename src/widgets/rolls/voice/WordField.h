// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>

// Where a syllable is written, on its note. A space, a hyphen or an underscore goes on to the next one; a line that is pasted goes note by note.
class WordField final : public juce::TextEditor
{
public:
	enum class Then { Stay, Next, Back };
	WordField();

	void begin(const juce::String &text);
	std::function<void(const juce::String &text, Then then)> onWrite; // never twice for the same syllable
	std::function<void()> onAway; // nothing is written

	bool keyPressed(const juce::KeyPress &key) override;
	void insertTextAtCaret(const juce::String &text) override;
	void focusLost(FocusChangeType cause) override;

private:
	void write(const juce::String &text, Then then);
	bool open = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WordField)
};
