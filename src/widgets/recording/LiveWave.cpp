// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/LiveWave.h"
#include "core/recording/LivePeaks.h"
#include "models/window/ui.hpp"

LiveWave::LiveWave()
{
	setName("Recorded sound");
	setInterceptsMouseClicks(false, false);
}

void LiveWave::show(const instrument::LivePeaks *peaks)
{
	const int now = peaks != nullptr ? peaks->count() : 0, wide = juce::jmin(getWidth() / 2, instrument::recording::PEAKS - 1);
	if (now == drawn && peaks == source && static_cast<int>(heights[0].size()) == wide)
		return;
	source = peaks;
	drawn = now;
	for (int c = 0; c < 2; ++c)
	{
		heights[c].assign(static_cast<std::size_t>(juce::jmax(0, wide)), 0.0f);
		for (int i = 0; i < wide && peaks != nullptr; ++i)
			heights[c][static_cast<std::size_t>(i)] = peaks->at(c, now - wide + i);
	}
	repaint();
}

void LiveWave::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	auto area = getLocalBounds().toFloat();
	g.setColour(juce::Colour(p.obsidian));
	g.fillRoundedRectangle(area, 8.0f);
	const float lane = 0.5f * area.getHeight();
	g.setColour(juce::Colour(p.gold));
	for (int c = 0; c < 2; ++c)
	{
		const float middle = lane * (static_cast<float>(c) + 0.5f);
		const auto count = heights[c].size();
		for (std::size_t i = 0; i < count; ++i)
		{
			const float half = juce::jmax(0.5f, std::sqrt(juce::jmin(1.0f, heights[c][i])) * 0.46f * lane); // a soft phrase is seen too
			g.fillRect(area.getRight() - 2.0f * static_cast<float>(count - i), middle - half, 1.2f, 2.0f * half);
		}
	}
	g.setColour(juce::Colour(p.terracotta));
	g.fillRect(area.removeFromRight(2.0f).reduced(0.0f, 3.0f));
}
