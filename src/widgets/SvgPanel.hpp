// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../style/Assets.h"
#include "../models/ui.hpp"

class SvgPanel : public juce::Component
{
public:
	SvgPanel(const char* svgFileName)
	{
		if (const auto svg = Assets::svg(svgFileName))
		{
			drawableSvg = juce::Drawable::createFromSVG(*svg);
			if (drawableSvg != nullptr)
			{
				ui::Palette palette;
				drawableSvg->replaceColour(juce::Colours::black, juce::Colour(palette.warmWhite).withAlpha(0.6f));
			}
		}
	}

	void paint(juce::Graphics& g) override
	{
		auto bounds = getLocalBounds().toFloat();
		ui::Palette palette;

		g.setColour(juce::Colour(palette.charcoal));
		g.fillRoundedRectangle(bounds, 4.0f);

		g.setColour(juce::Colour(palette.darkGrey).withAlpha(0.7f));
		g.drawRoundedRectangle(bounds.reduced(0.5f), 4.0f, 1.0f);

		if (drawableSvg != nullptr)
		{
			auto area = bounds.reduced(12.0f);
			drawableSvg->drawWithin(g, area, juce::RectanglePlacement::centred, 0.85f);
		}
	}

private:
	std::unique_ptr<juce::Drawable> drawableSvg;
};