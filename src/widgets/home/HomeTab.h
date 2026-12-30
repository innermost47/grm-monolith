// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/window/ui.hpp"

// One subject of the home, in the column on its left.
class HomeTab final : public juce::Button
{
public:
	explicit HomeTab(const juce::String &name) : juce::Button(name) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }

private:
	void paintButton(juce::Graphics &g, bool over, bool) override
	{
		const auto &p = ui::palette();
		const bool on = getToggleState();
		if (on || over)
		{
			g.setColour(on ? juce::Colour(p.warmWhite) : juce::Colour(p.warmWhite).withAlpha(0.08f));
			g.fillRoundedRectangle(getLocalBounds().toFloat(), 16.0f);
		}
		g.setColour(juce::Colour(on ? p.obsidian : p.warmWhite));
		g.setFont(juce::FontOptions(16.0f, juce::Font::bold));
		g.drawText(getName(), getLocalBounds().reduced(16, 0), juce::Justification::centredLeft);
	}
};
