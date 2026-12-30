// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/mix/FaderScale.hpp"
#include "models/window/ui.hpp"
#include "widgets/mix/PeakHold.h"

// One side of a standing meter: its level in the colour of what it measures, warmer near the top, and the peak it holds.
struct MeterBar
{
	static constexpr double WARM_DB = -6.0; // from here it warms up

	static void paint(juce::Graphics &g, juce::Rectangle<float> bar, const PeakHold &side, const instrument::FaderScale &scale, juce::Colour accent, bool clips)
	{
		const auto &p = ui::palette();
		const auto heightOf = [&bar](double share) { return bar.getBottom() - static_cast<float>(share) * bar.getHeight(); };
		const float warm = heightOf(scale.shareOfDb(WARM_DB)), top = heightOf(side.level);
		g.setColour(juce::Colour(p.obsidian));
		g.fillRoundedRectangle(bar, 3.0f);
		if (side.level > 0.0f)
		{
			g.setColour(accent);
			g.fillRoundedRectangle(bar.withTop(juce::jmax(top, juce::jmin(warm, bar.getBottom()))), 3.0f);
			if (top < warm)
			{
				g.setColour(juce::Colour(clips ? p.terracottaLight : p.amber));
				g.fillRect(bar.withTop(top).withBottom(warm));
			}
		}
		if (side.held > 0.01f)
		{
			g.setColour(juce::Colour(p.warmWhite).withAlpha(0.85f));
			g.fillRect(bar.withTop(heightOf(side.held)).withHeight(2.0f));
		}
	}
};
