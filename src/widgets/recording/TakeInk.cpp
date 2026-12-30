// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeInk.h"
#include <array>
#include <cmath>

namespace
{
	constexpr float SOFT = 0.7f; // a soft phrase is seen too
}

void TakeInk::draw(juce::Graphics &g, const instrument::TakeSession &take, const Frames &frames, int channel, juce::Rectangle<float> lane, float strength)
{
	const auto *peaks = take.peaks();
	if (peaks == nullptr)
		return;
	const auto &p = ui::palette();
	const auto clip = g.getClipBounds().toFloat();
	const float middle = lane.getCentreY();
	const auto ink = juce::Colour(p.gold).withMultipliedAlpha(strength), shade = juce::Colour(p.charcoalLight);
	std::int64_t start = 0;
	for (const auto &one : take.edit().clips())
	{
		const auto end = start + one.length();
		const float first = juce::jmax(0.0f, clip.getX(), frames.x(start)), last = juce::jmin(frames.width, clip.getRight(), frames.x(end));
		juce::RectangleList<float> columns;
		for (int x = static_cast<int>(std::floor(first)); x < last; ++x)
		{
			const auto a = juce::jlimit(start, end, frames.at(static_cast<float>(x))), b = juce::jlimit(start, end, juce::jmax(a + 1, frames.at(static_cast<float>(x + 1))));
			const auto from = one.from + a - start, to = one.from + b - start;
			const float high = channel >= 0 ? peaks->highest(channel, from, to) : juce::jmax(peaks->highest(0, from, to), peaks->highest(1, from, to));
			const float half = juce::jmax(0.5f, 0.48f * lane.getHeight() * std::pow(high, SOFT));
			columns.addWithoutMerging({static_cast<float>(x), middle - half, 1.0f, 2.0f * half});
		}
		const bool original = take.is(instrument::TakeAct::Original);
		g.setColour((original ? one.pasted : one.cut || one.silent) ? shade : ink);
		g.fillRectList(columns);
		start = end;
	}
}
