// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "widgets/shell/UiContext.h"

// Every consonant a mouth can make: the place across, from the lips to the cords, the way down. The one that is said is lit. What a click does
// belongs to whoever shows it.
class ConsonantTable final : public juce::Component, public juce::SettableTooltipClient
{
public:
	explicit ConsonantTable(juce::Colour colour);

	void light(int consonant); // of SpokenSounds, or -1
	std::function<void(int consonant)> onPress; // -1: let go
	juce::Rectangle<float> boundsOf(int consonant) const;
	void setNarrow(bool cords); // where there is little room: one sign for a place, with the cords or without, and no name around

	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &) override { point(-1); }
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &) override;

private:
	struct Sign { int sound; juce::Rectangle<float> area; };
	juce::Rectangle<float> cell(int row, int column) const;
	std::vector<Sign> signs() const;
	int at(juce::Point<float> position) const;
	void point(int consonant);

	const juce::Colour ink;
	int lit = -1, pointed = -1;
	bool pressed = false, narrow = false, beating = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ConsonantTable)
};
