// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <vector>

// A few choices side by side in one dark groove, the chosen one lit.
class Segments : public juce::Component, public juce::SettableTooltipClient
{
public:
	Segments(const juce::String &name, const juce::StringArray &labels);

	void choose(int index, bool tell);
	int getChosen() const { return chosen; }
	int size() const { return static_cast<int>(buttons.size()); }
	void setLit(juce::Colour fill, juce::Colour ink);
	std::function<void(int)> onChoose;
	juce::TextButton &button(int index) { return *buttons[static_cast<std::size_t>(index)]; }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	std::vector<std::unique_ptr<juce::TextButton>> buttons;
	int chosen = 0;
};
