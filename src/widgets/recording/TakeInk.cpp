// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeInk.h"
#include <array>
#include <cmath>
#include "core/recording/finish/FinishedPeaks.h"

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
	const auto &edit = take.edit();
	const auto &levels = take.levels();
	const bool original = take.is(instrument::TakeAct::Original), polished = !original && !edit.polish().isNone();
	const auto fades = original ? instrument::TakeFades{} : edit.heardFades();
	const auto length = edit.heard();
	const float flat = polished ? static_cast<float>(std::pow(10.0, levels.gain / 20.0)) : 1.0f;
	const auto heardIn = [&](int c, std::int64_t from, std::int64_t to, float bare)
	{
		const float made = polished && levels.shape != nullptr ? levels.shape->highest(c, from, to, bare) : 0.0f;
		return made > 0.0f ? made : bare * flat; // what comes back was not looked at yet
	};
	const auto tall = [&](float high) { return juce::jmax(0.5f, 0.48f * lane.getHeight() * std::pow(juce::jmin(1.0f, high), SOFT)); };
	std::int64_t start = 0, before = 0; // before: what is heard of the clips that are passed
	for (const auto &one : edit.clips())
	{
		const auto end = start + one.length();
		const bool dark = original ? one.pasted : one.cut || one.silent;
		const float first = juce::jmax(0.0f, clip.getX(), frames.x(start)), last = juce::jmin(frames.width, clip.getRight(), frames.x(end));
		juce::RectangleList<float> played, heard;
		for (int x = static_cast<int>(std::floor(first)); x < last; ++x)
		{
			const auto a = juce::jlimit(start, end, frames.at(static_cast<float>(x))), b = juce::jlimit(start, end, juce::jmax(a + 1, frames.at(static_cast<float>(x + 1))));
			const auto from = one.from + a - start, to = one.from + b - start;
			float bare = 0.0f, now = 0.0f;
			for (const int c : {0, 1})
				if (channel < 0 || c == channel)
				{
					const float high = peaks->highest(c, from, to);
					bare = juce::jmax(bare, high);
					if (!dark)
						now = juce::jmax(now, heardIn(c, from, to, high));
				}
			if (!dark && (fades.in > 0 || fades.out > 0))
				now *= static_cast<float>(juce::jmax(fades.gain(before + a - start, length), fades.gain(before + b - start, length)));
			const float was = tall(bare), is = tall(now);
			if (dark || was > is + 0.25f)
				played.addWithoutMerging({static_cast<float>(x), middle - was, 1.0f, 2.0f * was});
			if (!dark)
				heard.addWithoutMerging({static_cast<float>(x), middle - is, 1.0f, 2.0f * is});
		}
		g.setColour(shade);
		g.fillRectList(played);
		g.setColour(ink);
		g.fillRectList(heard);
		start = end;
		before += one.cut ? 0 : one.length();
	}
}
