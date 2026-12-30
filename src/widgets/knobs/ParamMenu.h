// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/MenuPill.h"
#include "widgets/knobs/ParamControl.h"

// A choice parameter: the chosen one with its icon, and the list of the others behind it.
class ParamMenu : public ParamControl
{
public:
	// `first`: the first choice the list offers (a body's list leaves "Off" to the switch of the module).
	ParamMenu(UiContext &context, const juce::String &parameterId, juce::Colour accent, int first = 0);

	void resized() override { pill.setBounds(getLocalBounds()); }
	MenuPill &getPill() { return pill; }
	int getChoice() const { return chosen; }
	// Sets the parameter as a click on that line does.
	void choose(int index);
	// Called after the user picked a line, the one already chosen included.
	std::function<void()> onPick;
	// Greys a line that would not be heard; none without it.
	std::function<bool(int)> isHeard;
	// Names a line for the current body, in place of the parameter's own name.
	std::function<juce::String(int)> nameOf;
	std::function<std::string(int)> iconOf;
	// The line a value stands for, when an older sound says it in another way.
	std::function<int(int)> lineOf;
	void refresh() { show(juce::roundToInt(parameter.convertFrom0to1(parameter.getValue()))); }
	const juce::String &getText() const { return pill.getChoice(); } // what it shows
	// From this choice on, each is a MIDI note: the list groups them by octave.
	void setPitches(int firstPitch) { pitches = firstPitch; }
	// How many choices this body has; the parameter may keep one beyond, for a body that has more.
	void setCount(int choices);
	int getCount() const { return count; }

protected:
	std::function<void(int)> write; // in place of setting the parameter alone

private:
	void paint(juce::Graphics &) override {}
	juce::Rectangle<int> captionBounds() const override { return {}; }
	void open();
	void show(int index);
	int displayedChoice() const { return chosen < count ? chosen : firstChoice; }
	juce::String nameAt(int index) const;
	std::string iconAt(int index) const;
	void add(juce::PopupMenu &menu, int index) const;

	MenuPill pill;
	const juce::StringArray names;
	std::vector<const char *> icons;
	const int firstChoice;
	int count = 0, pitches = -1;
	int chosen = 0;
	juce::ParameterAttachment link;
};
