// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// Compact tabs share the module accent and keep the full cell as a hit target.
class LfoTab : public juce::TextButton
{
public:
	void paintButton(juce::Graphics &g, bool over, bool down) override
	{
		const bool selected = getToggleState();
		auto fill = findColour(selected ? buttonOnColourId : buttonColourId);
		if (over || down)
			fill = fill.brighter(down ? 0.3f : 0.15f);
		g.setColour(fill);
		g.fillRoundedRectangle(getLocalBounds().toFloat(), 2.5f);
		g.setColour(findColour(selected ? textColourOnId : textColourOffId).withMultipliedAlpha(isEnabled() ? 1.0f : 0.45f));
		g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
		g.drawFittedText(getButtonText(), getLocalBounds(), juce::Justification::centred, 1);
	}
};
