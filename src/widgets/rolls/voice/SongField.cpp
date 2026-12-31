// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SongField.h"
#include <utility>
#include "models/window/ui.hpp"

SongField::SongField()
{
	const auto &p = ui::palette();
	setName("Song");
	setMultiLine(true, true);
	setReturnKeyStartsNewLine(true);
	setFont(juce::FontOptions(ui::Typography{}.regular));
	setColour(backgroundColourId, juce::Colour(p.obsidian));
	setColour(textColourId, juce::Colour(p.warmWhite));
	setColour(outlineColourId, juce::Colour(p.goldLight));
	setColour(focusedOutlineColourId, juce::Colour(p.goldLight));
	setColour(highlightColourId, juce::Colour(p.gold).withAlpha(0.4f));
	setIndents(8, 6);
	setTooltip("One line, one bar. A hyphen cuts a word where the artist wants; an underscore lets a vowel go on over one more note. Ctrl and Enter: done. Escape: as before.");
}

void SongField::begin(const juce::StringArray &lines, int line)
{
	open = true;
	setText(lines.joinIntoString("\n"), juce::dontSendNotification);
	juce::StringArray before(lines);
	before.removeRange(line + 1, before.size());
	setCaretPosition(before.joinIntoString("\n").length());
}

void SongField::finish()
{
	if (!std::exchange(open, false) || !onWrite)
		return;
	auto lines = juce::StringArray::fromLines(getText());
	while (!lines.isEmpty() && lines[lines.size() - 1].trim().isEmpty())
		lines.remove(lines.size() - 1);
	onWrite(lines);
}

bool SongField::keyPressed(const juce::KeyPress &key)
{
	if (key.getKeyCode() == juce::KeyPress::escapeKey)
	{
		if (std::exchange(open, false) && onAway)
			onAway();
	}
	else if (key.getKeyCode() == juce::KeyPress::returnKey && (key.getModifiers().isCommandDown() || key.getModifiers().isCtrlDown()))
		finish();
	else
		juce::TextEditor::keyPressed(key);
	return true; // a letter typed here plays no key and starts nothing
}

void SongField::focusLost(FocusChangeType cause)
{
	juce::TextEditor::focusLost(cause);
	finish();
}
