// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../style/Assets.h"
#include "BinaryData.h"
#include "../models/ui.hpp"

class LogoPanel : public juce::Component
{
public:
	LogoPanel(const juce::String& textToDraw, const char* svgFileName = nullptr)
		: text(textToDraw)
	{
		if (svgFileName != nullptr && std::strlen(svgFileName) > 0)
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

		auto innerBounds = bounds.reduced(10.0f);

		if (drawableSvg != nullptr)
		{
			auto svgArea = innerBounds.removeFromTop(innerBounds.getHeight() - 24.0f);
			//drawableSvg->drawWithin(g, svgArea, juce::RectanglePlacement::centred, 0.2f);
		}

		if (text.isNotEmpty())
		{
			g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.85f));
			g.setFont(juce::Font(juce::FontOptions(michromaTypeface).withHeight(12.0f)));
			g.drawText(text, innerBounds.removeFromBottom(24.0f), juce::Justification::bottomRight, true);
		}
	}

private:
	std::unique_ptr<juce::Drawable> drawableSvg;
	juce::String text;
	juce::Typeface::Ptr michromaTypeface;
};