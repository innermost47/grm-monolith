// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "BrushArc.h"
#include "BrushStroke.h"
#include <cmath>
#include <vector>

namespace
{
	constexpr int POINTS = 40; // along the whole dial
	// Half widths, shares of the radius.
	constexpr float THIN = 0.03f, THICK = 0.17f;
	constexpr float LANDING = 0.045f, LANDED_OVER = 0.045f; // the brush pressed where it lands; share of the dial
	constexpr float NIB = 0.16f, NIB_ANGLE = 0.7f;			 // fuller across the nib, thinner along it
	constexpr float HAND = 0.09f;							 // the edges of a hand, shares of the width
	constexpr float DROP = 0.12f, DROP_GROWS = 0.15f, DROP_LONG = 1.16f, DROP_NARROW = 0.93f, DROP_TILT = 0.45f;

	// Where the hairs part and leave the paper bare: along the dial, and across the stroke from its inner to its outer edge.
	struct Streak
	{
		float from, to, across, width;
	};
	constexpr Streak STREAKS[] = {{0.42f, 0.66f, 0.38f, 0.10f}, {0.56f, 0.87f, -0.30f, 0.11f}, {0.74f, 0.95f, 0.10f, 0.09f}};
	constexpr float WET = 0.07f; // share of the dial before the drop where the ink fills everything

	constexpr float WRIST = 3.0f; // turns of the wrist along the dial

	void outline(juce::Path &path, const std::vector<juce::Point<float>> &there, const std::vector<juce::Point<float>> &back)
	{
		path.startNewSubPath(there.front());
		for (std::size_t i = 1; i < there.size(); ++i)
			path.lineTo(there[i]);
		for (std::size_t i = back.size(); i-- > 0;)
			path.lineTo(back[i]);
		path.closeSubPath();
	}
}

juce::Point<float> BrushArc::at(float share, float away) const
{
	const float angle = start + share * (end - start);
	return centre + juce::Point<float>(std::sin(angle), -std::cos(angle)) * (distance + away);
}

juce::Path BrushArc::stroke(float share) const
{
	const auto half = [this](float along)
	{
		const float landing = along / LANDED_OVER;
		const float full = THIN + THICK * along + LANDING * std::exp(-landing * landing);
		return radius * full * (1.0f + NIB * std::cos(2.0f * (start + along * (end - start) - NIB_ANGLE)));
	};
	const auto ribbon = [&](juce::Path &path, float from, float to, const auto &inner, const auto &outer)
	{
		const int count = juce::jmax(3, static_cast<int>(std::ceil((to - from) * POINTS)));
		std::vector<juce::Point<float>> out, in;
		for (int i = 0; i <= count; ++i)
		{
			const float along = from + (to - from) * static_cast<float>(i) / static_cast<float>(count);
			out.push_back(at(along, outer(along)));
			in.push_back(at(along, inner(along)));
		}
		outline(path, out, in);
	};

	juce::Path path;
	path.setUsingNonZeroWinding(true);
	ribbon(path, 0.0f, share, [&](float a) { return -half(a) * (1.0f + HAND * BrushStroke::edge(WRIST * a, 1.0f)); }, [&](float a) { return half(a) * (1.0f + HAND * BrushStroke::edge(WRIST * a, 4.0f)); });
	// Turned the other way round, a streak is a hole in the stroke. It closes at both ends.
	for (const auto &streak : STREAKS)
	{
		const float to = juce::jmin(streak.to, share - WET);
		if (to - streak.from < 0.05f)
			continue;
		const auto side = [&](float a, float sign)
		{
			const float open = std::sin(juce::MathConstants<float>::pi * (a - streak.from) / (to - streak.from));
			return half(a) * (streak.across + sign * streak.width * open);
		};
		ribbon(path, streak.from, to, [&](float a) { return side(a, 1.0f); }, [&](float a) { return side(a, -1.0f); });
	}

	const float drop = radius * (DROP + DROP_GROWS * share);
	juce::Path lifted;
	lifted.addEllipse(-drop * DROP_LONG, -drop * DROP_NARROW, 2.0f * drop * DROP_LONG, 2.0f * drop * DROP_NARROW);
	const auto tip = at(share);
	path.addPath(lifted, juce::AffineTransform::rotation(start + share * (end - start) + DROP_TILT).translated(tip.x, tip.y));
	return path;
}
