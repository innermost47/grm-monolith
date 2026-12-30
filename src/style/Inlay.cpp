// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/Inlay.h"
#include <cmath>
#include <vector>
#include "models/window/ui.hpp"

namespace
{
	using Figure = instrument::light::OrnamentFigure;
	constexpr float HEART = 0.45f;								// of the furthest it moves
	constexpr float PALE = 0.16f, PALER = 0.28f, FAINT = 0.42f; // of light in the sleeping wood: the pieces, their hearts, the threads
	constexpr float THREAD = 0.0035f, FINEST = 0.18f, BROADEST = 0.7f; // half of a thread: of the width, px
	constexpr int SOFT = 6;										// steps of the front that wakes it
	constexpr float FRONT = 0.09f;
	constexpr float WOOD = 0.14f; // how warm it is
}

Inlay::Matter Inlay::worn(juce::Colour piece)
{
	const auto &p = ui::palette();
	const juce::Colour gold(p.gold), white(p.warmWhite);
	return {juce::Colour(p.obsidian).interpolatedWith(gold, WOOD), gold.interpolatedWith(white, 0.4f), piece, white, gold};
}

void Inlay::make(const Figure &figure, const Cut &cut, juce::Rectangle<float> place, float scale, const Matter &matter)
{
	const float side = juce::jmin(place.getWidth(), place.getHeight());
	shape = cut;
	area = place.withSizeKeepingCentre(side, side);
	asleep = awake = hearts = {};
	const int width = juce::roundToInt(side * scale);
	if (width <= 0)
		return;
	for (auto *image : {&asleep, &awake, &hearts})
		*image = juce::Image(juce::Image::ARGB, width, width, true);
	juce::Image::BitmapData still(asleep, juce::Image::BitmapData::writeOnly), lit(awake, juce::Image::BitmapData::writeOnly), warm(hearts, juce::Image::BitmapData::writeOnly);
	const float gold = scale * juce::jlimit(FINEST, BROADEST, THREAD * side);
	const auto lay = [](juce::Colour under, juce::Colour over, float share) { return under.interpolatedWith(over, juce::jlimit(0.0f, 1.0f, share)); };
	const auto pale = [&](float light) { return matter.wood.interpolatedWith(matter.pale, light); };
	// Its right side is the mirror of its left: half of it is worked out, and a pixel more for the slopes.
	const double half = 0.5 * width;
	const int across = (width + 1) / 2 + 1;
	std::vector<float> field(figure.empty() ? 0 : static_cast<std::size_t>(across * (width + 1)));
	for (std::size_t i = 0; i < field.size(); ++i)
	{
		const double x = static_cast<double>(i % static_cast<std::size_t>(across)) + 0.5 - half, y = static_cast<double>(i / static_cast<std::size_t>(across)) + 0.5 - half;
		field[i] = figure.at(std::hypot(x, y) / half, std::atan2(x, -y));
	}
	for (int y = 0; y < width; ++y)
		for (int x = 0; x < (width + 1) / 2; ++x)
		{
			auto dark = matter.wood, bright = matter.wood;
			float heart = 0.0f;
			if (!figure.empty())
			{
				const auto *here = field.data() + y * across + x;
				const float moves = *here;
				const float slope = juce::jmax(1.0e-5f, std::hypot(here[1] - moves, here[across] - moves)); // per pixel: every edge is as sharp as the screen
				const float piece = 0.5f + moves / slope, thread = 0.5f + gold - std::abs(moves) / slope;
				heart = juce::jlimit(0.0f, 1.0f, 0.5f + (moves - HEART) / slope);
				dark = lay(lay(lay(dark, pale(PALE), piece), pale(PALER), heart), pale(FAINT), 0.7f * juce::jlimit(0.0f, 1.0f, thread));
				bright = lay(lay(bright, matter.piece, piece), matter.thread, thread);
			}
			for (const int column : {x, width - 1 - x})
			{
				still.setPixelColour(column, y, dark);
				lit.setPixelColour(column, y, bright);
				warm.setPixelColour(column, y, matter.heart.withAlpha(heart));
			}
		}
}

juce::Path Inlay::disc(double share) const
{
	const float across = area.getWidth() * static_cast<float>(share);
	juce::Path path;
	path.addEllipse(juce::Rectangle<float>(across, across).withCentre(area.getCentre()));
	return path;
}

void Inlay::wake(juce::Graphics &g, const juce::Image &image, float share) const
{
	for (int i = 0; i < SOFT && share > 0.0f; ++i)
	{
		// Each step covers a share of what is left asleep: the last one stands a little ahead of the energy.
		const juce::Graphics::ScopedSaveState step(g);
		const float reached = juce::jlimit(0.0f, 1.0f, share + FRONT * (0.5f - static_cast<float>(i) / (SOFT - 1)));
		g.reduceClipRegion(disc(shape.mouth + reached * (Figure::OUTER - shape.mouth)));
		g.setOpacity(1.0f / static_cast<float>(SOFT - i));
		g.drawImage(image, area);
	}
}

void Inlay::paint(juce::Graphics &g, float pieces, float warmth, float turned) const
{
	if (asleep.isNull())
		return;
	auto ring = disc(Figure::OUTER);
	ring.addPath(disc(shape.mouth));
	ring.setUsingNonZeroWinding(false);
	{
		const juce::Graphics::ScopedSaveState whole(g);
		g.reduceClipRegion(ring);
		g.addTransform(juce::AffineTransform::rotation(turned, area.getCentreX(), area.getCentreY()));
		g.setOpacity(1.0f);
		g.drawImage(asleep, area);
		wake(g, awake, pieces);
		wake(g, hearts, warmth);
	}
}
