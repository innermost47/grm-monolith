// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../core/PresetLibrary.h"
#include "UiContext.h"

// The user's own library at the top of a menu: to save what is there now, to take one back, to delete one, each with the
// dialog it needs. `owner` opens the menu and keeps this object: once it is gone, no line does anything.
class LibraryMenu
{
public:
	// `thing`: what the library holds ("sound"); `whose`: what a new one is taken from ("Alpha").
	LibraryMenu(UiContext &context, juce::Component &owner, const instrument::PresetLibrary &library, const juce::String &thing, const juce::String &whose);

	std::function<bool(const juce::String &name)> onSave, onTake; // false: it could not be done
	std::function<void()> onChange;								  // the library has more or less than before
	std::function<juce::String()> called;						  // the name a new one is proposed, if it has one already
	std::function<void(juce::PopupMenu::Item &line, const juce::String &name)> dress; // the line of one of them, if it has more than a name
	void addTo(juce::PopupMenu &menu) const;

private:
	void save() const;
	void take(const juce::String &name) const;
	void remove(const juce::String &name) const;
	void tell(const juce::String &message) const;
	std::function<void()> line(std::function<void(const LibraryMenu &)> action) const;

	UiContext &ui;
	juce::Component &owner;
	const instrument::PresetLibrary &library;
	const juce::String thing, whose;
};
