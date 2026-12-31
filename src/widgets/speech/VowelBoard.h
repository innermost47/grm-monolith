// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/speech/VowelSpot.hpp"
#include "widgets/shell/UiContext.h"

// The map of the vowels: the tongue in front at the left, at the back at the right, the mouth more open towards the foot. A finger goes anywhere
// on it, between the names too.
class VowelBoard final : public juce::Component, public juce::SettableTooltipClient
{
public:
	explicit VowelBoard(juce::Colour colour);

	void light(int vowel); // of SpokenSounds, or -1
	std::function<void(instrument::VowelSpot at)> onDrag;
	std::function<void()> onLeave;
	juce::Point<float> placeOf(instrument::VowelSpot at) const;

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override { mouseDrag(e); }
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &) override;

private:
	juce::Rectangle<float> map() const;
	instrument::VowelSpot under(juce::Point<float> position) const;

	const juce::Colour ink;
	int lit = -1;
	bool held = false;
	std::vector<juce::Point<float>> trail; // of the finger, the last one last
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VowelBoard)
};
