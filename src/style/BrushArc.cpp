// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/BrushArc.h"
#include <cmath>

namespace
{
	constexpr int POINTS = 24; // on each side of the stroke
	// Shares of the radius: half the width where it starts and what the whole dial adds to it, then the bud at its end.
	constexpr float THIN = 0.03f, THICK = 0.17f;
	constexpr float BUD = 0.12f, BUD_GROWS = 0.15f;
}

juce::Point<float> BrushArc::at(float share, float away) const
{
	const float angle = start + share * (end - start);
	return centre + juce::Point<float>(std::sin(angle), -std::cos(angle)) * (distance + away);
}

juce::Path BrushArc::stroke(float share, float rest) const
{
	const float length = share - rest, outwards = length < 0.0f ? -1.0f : 1.0f; // always traced the same way round, as its bud
	juce::Path path;
	path.setUsingNonZeroWinding(true);
	for (int i = 0; i <= 2 * POINTS + 1; ++i)
	{
		const bool outside = i <= POINTS;
		const float along = length * static_cast<float>(outside ? i : 2 * POINTS + 1 - i) / POINTS;
		const float half = radius * (THIN + THICK * std::abs(along));
		const auto p = at(rest + along, outside ? outwards * half : -outwards * half);
		i == 0 ? path.startNewSubPath(p) : path.lineTo(p);
	}
	path.closeSubPath();
	const float bud = radius * (BUD + BUD_GROWS * std::abs(length));
	path.addEllipse(juce::Rectangle<float>(2.0f * bud, 2.0f * bud).withCentre(at(share)));
	return path;
}
