// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/LiveMark.h"
#include "models/window/ui.hpp"
#include "style/BrushStroke.h"

void LiveMark::accent(juce::Graphics &g, juce::Point<float> centre, float radius)
{
	g.setColour(juce::Colour(ui::palette().goldLight));
	g.drawEllipse(juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(centre), 1.5f);
}

void LiveMark::paint(juce::Graphics &g, juce::Point<float> centre, float radius, float velocity)
{
	constexpr float WIDTH = 1.5f, LEAST = 0.55f, FILL = 0.18f; // px; share of the radius, of the ink
	const auto seed = BrushStroke::drop(centre, radius * (LEAST + (1.0f - LEAST) * juce::jlimit(0.0f, 1.0f, velocity)));
	const auto gold = juce::Colour(ui::palette().goldLight);
	g.setColour(gold.withAlpha(FILL));
	g.fillPath(seed);
	g.setColour(gold);
	g.strokePath(seed, juce::PathStrokeType(WIDTH));
}
