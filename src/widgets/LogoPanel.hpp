// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "BinaryData.h"
#include "../models/ui.hpp"

// The plugin's name in the round title font, at the top left of the window.
class LogoPanel : public juce::Component
{
public:
	explicit LogoPanel(const juce::String &textToDraw)
		: text(textToDraw),
		  title(juce::Typeface::createSystemTypefaceFor(BinaryData::title_ttf, BinaryData::title_ttfSize))
	{
		setInterceptsMouseClicks(false, false);
	}

	void paint(juce::Graphics &g) override
	{
		const ui::Palette &palette = ui::palette();
		g.setColour(juce::Colour(palette.warmWhite).withAlpha(TEXT_ALPHA));
		g.setFont(juce::Font(juce::FontOptions(title).withHeight(TEXT_HEIGHT)));
		g.drawText(text, getLocalBounds().reduced(PADDING, 0), juce::Justification::centredLeft, true);
	}

private:
	static constexpr float TEXT_HEIGHT = 17.0f;
	static constexpr float TEXT_ALPHA = 0.85f;
	static constexpr int PADDING = 12;

	juce::String text;
	juce::Typeface::Ptr title;
};
