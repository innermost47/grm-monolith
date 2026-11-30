// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "BinaryData.h"
#include "../models/ui.hpp"

class LogoPanel : public juce::Component
{
public:
	LogoPanel(const juce::String& textToDraw)
		: text(textToDraw)
	{
		michromaTypeface = juce::Typeface::createSystemTypefaceFor(BinaryData::michroma_ttf, BinaryData::michroma_ttfSize);
	}

	void paint(juce::Graphics& g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::Palette palette;

		g.setColour(juce::Colour(palette.charcoal));
		g.fillRoundedRectangle(bounds, 4.0f);

		g.setColour(juce::Colour(palette.darkGrey).withAlpha(0.7f));
		g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

		if (text.isNotEmpty())
		{
			g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.85f));
			g.setFont(juce::Font(juce::FontOptions(michromaTypeface).withHeight(13.0f)));
			g.drawText(text, bounds.reduced(14.0f), juce::Justification::bottomRight, true);
		}
	}

private:
	juce::String text;
	juce::Typeface::Ptr michromaTypeface;
};