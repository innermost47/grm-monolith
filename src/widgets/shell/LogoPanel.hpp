// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "BinaryData.h"
#include "core/projects/Identity.hpp"
#include "models/window/ui.hpp"

// The plugin's name in the round title font and, small under it, what it is powered by.
class LogoPanel : public juce::Component
{
public:
	LogoPanel() : title(juce::Typeface::createSystemTypefaceFor(BinaryData::title_ttf, BinaryData::title_ttfSize)) { setInterceptsMouseClicks(false, false); }

	void paint(juce::Graphics &g) override
	{
		const auto light = juce::Colour(ui::palette().warmWhite);
		auto area = getLocalBounds().reduced(PADDING, 0);
		area = area.withSizeKeepingCentre(area.getWidth(), juce::jmin(area.getHeight(), NAME_ROW + POWERED_ROW));
		g.setColour(light);
		g.setFont(juce::Font(juce::FontOptions(title).withHeight(TEXT_HEIGHT)));
		g.drawText(instrument::identity::NAME, area.removeFromTop(area.getHeight() - POWERED_ROW), juce::Justification::centredLeft, true);
		g.setColour(light.withAlpha(POWERED_ALPHA));
		g.setFont(juce::FontOptions(POWERED_HEIGHT));
		g.drawFittedText(instrument::identity::POWERED_BY, area, juce::Justification::centredLeft, 1, 0.8f);
	}

private:
	static constexpr int PADDING = 8, NAME_ROW = 26, POWERED_ROW = 13;
	static constexpr float TEXT_HEIGHT = 23.0f, POWERED_HEIGHT = 11.0f, POWERED_ALPHA = 0.6f;

	juce::Typeface::Ptr title;
};
