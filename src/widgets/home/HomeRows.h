// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>
#include "widgets/knobs/AnalogSwitch.h"
#include "widgets/shell/MenuPill.h"

// A page of the home made of lines: the name of a setting, what it is on, and what changes it. Its lines are written again each
// time what they tell has changed.
class HomeRows : public juce::Component
{
public:
	void paint(juce::Graphics &g) override;
	void resized() override;

protected:
	void clear();
	MenuPill &menu(const juce::String &name, const juce::String &choice, std::function<void(juce::PopupMenu &)> fill);
	AnalogSwitch &toggle(const juce::String &name, bool on, std::function<void(bool)> change);
	juce::TextButton &button(const juce::String &text, std::function<void()> onClick); // at the end of the last line
	void place(const juce::String &name, std::unique_ptr<juce::Component> control);	 // over the whole line
	void line(const juce::String &name, const juce::String &tells = {});				 // with nothing to change
	void say(const juce::String &message);												 // under the lines

private:
	struct Row
	{
		juce::String name, tells;
		std::unique_ptr<juce::Component> control;
		std::vector<std::unique_ptr<juce::TextButton>> buttons;
	};
	int rowHeight() const; // the usual one, less when there are many
	std::vector<Row> rows;
	juce::String message;
	static constexpr int ROW = 54, CONTROL = 40, NAME = 210, MENU = 340, BUTTON = 150, GAP = 10;
};
