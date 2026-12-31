// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/WordField.h"
#include "models/window/ui.hpp"

WordField::WordField()
{
	const auto &p = ui::palette();
	setName("Syllable");
	setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	setColour(backgroundColourId, juce::Colour(p.obsidian));
	setColour(textColourId, juce::Colour(p.warmWhite));
	setColour(outlineColourId, juce::Colour(p.goldLight));
	setColour(focusedOutlineColourId, juce::Colour(p.goldLight));
	setColour(highlightColourId, juce::Colour(p.gold).withAlpha(0.4f));
	setSelectAllWhenFocused(true);
	setIndents(4, 1);
	setJustification(juce::Justification::centredLeft);
	setTooltip("Space: the next word, on the next note. Hyphen: the same word goes on. Underscore: the vowel goes on. Enter: done. Escape: as before.");
}

void WordField::begin(const juce::String &text)
{
	open = true;
	setText(text, juce::dontSendNotification);
	selectAll();
}

void WordField::write(const juce::String &text, Then then)
{
	if (std::exchange(open, false) && onWrite)
		onWrite(text, then);
}

bool WordField::keyPressed(const juce::KeyPress &key)
{
	const int code = key.getKeyCode();
	const bool whole = getHighlightedRegion().getLength() == getText().length(), first = getCaretPosition() == 0, last = getCaretPosition() == getText().length();
	if (code == juce::KeyPress::returnKey)
		write(getText(), Then::Stay);
	else if (code == juce::KeyPress::escapeKey)
	{
		if (std::exchange(open, false) && onAway)
			onAway();
	}
	else if (code == juce::KeyPress::tabKey)
		write(getText(), key.getModifiers().isShiftDown() ? Then::Back : Then::Next);
	else if (code == juce::KeyPress::rightKey && last && !whole && !key.getModifiers().isAnyModifierKeyDown())
		write(getText(), Then::Next);
	else if ((code == juce::KeyPress::leftKey && first && !whole && !key.getModifiers().isAnyModifierKeyDown()) || (code == juce::KeyPress::backspaceKey && isEmpty()))
		write(getText(), Then::Back);
	else
		juce::TextEditor::keyPressed(key);
	return true; // a letter typed here plays no key and starts nothing
}

void WordField::insertTextAtCaret(const juce::String &text)
{
	const auto range = getHighlightedRegion();
	const auto whole = getText().replaceSection(range.getStart(), range.getLength(), text);
	if (text == " " || text == "\n")
		return write(getText(), Then::Next);
	if (text == "-" && whole.length() > 1 && whole.endsWithChar('-'))
		return write(whole, Then::Next);
	if (text == "_" && whole == "_")
		return write(whole, Then::Next);
	if (text.length() > 1 && text.trim().containsAnyOf(" \t\r\n-_"))
		return write(whole, Then::Next);
	juce::TextEditor::insertTextAtCaret(text);
}

void WordField::focusLost(FocusChangeType cause)
{
	juce::TextEditor::focusLost(cause);
	write(getText(), Then::Stay);
}
