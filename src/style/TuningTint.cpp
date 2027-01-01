// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/TuningTint.h"
#include <cmath>
#include "models/window/ui.hpp"
#include "style/BrushStroke.h"

namespace
{
	constexpr float LEAST = 1.0f, FULL = 50.0f; // cents: what nobody hears, and a quarter tone
	constexpr float FAINT = 0.3f, STRONG = 0.95f; // opacity at the edge, at the least and from a quarter tone on
	constexpr float REACH = 0.8f;				// of the height, where it has faded away
	constexpr float BANDS[] = {0.62f, 0.34f};	// of the width of a line that bends
}

bool TuningTint::shows(float cents) { return std::abs(cents) >= LEAST; }

juce::Colour TuningTint::colour(float cents)
{
	const auto &p = ui::palette();
	return juce::Colour(cents > 0.0f ? p.sharpened : p.flattened).withAlpha(FAINT + (STRONG - FAINT) * std::sqrt(juce::jmin(1.0f, std::abs(cents) / FULL)));
}

void TuningTint::wash(juce::Graphics &g, const juce::Path &shape, juce::Rectangle<float> row, float cents, float alpha)
{
	if (!shows(cents))
		return;
	const auto ink = colour(cents).withMultipliedAlpha(alpha);
	const float from = cents > 0.0f ? row.getY() : row.getBottom(), way = (cents > 0.0f ? REACH : -REACH) * row.getHeight();
	g.setGradientFill(juce::ColourGradient(ink, 0.0f, from, ink.withAlpha(0.0f), 0.0f, from + way, false));
	g.fillPath(shape);
}

void TuningTint::wash(juce::Graphics &g, juce::Rectangle<float> key, float corner, float cents, float alpha)
{
	if (!shows(cents))
		return;
	juce::Path shape;
	shape.addRoundedRectangle(key, corner);
	wash(g, shape, key, cents, alpha);
}

void TuningTint::edge(juce::Graphics &g, const std::vector<juce::Point<float>> &centres, const std::vector<float> &widths, float cents, float alpha)
{
	if (!shows(cents))
		return;
	g.setColour(colour(cents).withMultipliedAlpha(0.6f * alpha));
	for (const float share : BANDS)
	{
		auto line = centres;
		auto thick = widths;
		for (std::size_t i = 0; i < line.size(); ++i)
		{
			line[i].y += (cents > 0.0f ? -0.5f : 0.5f) * (1.0f - share) * widths[i]; // its outer side is that of the note
			thick[i] *= share;
		}
		g.fillPath(BrushStroke::ribbon(line, thick));
	}
}
