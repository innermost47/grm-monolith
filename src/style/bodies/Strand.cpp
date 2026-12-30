// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/Strand.h"
#include <cmath>

using namespace sketch;

namespace
{
	constexpr float THIN = 0.3f, THICK = 1.3f; // px of half a string of the average gauge, at both ends of the knob
	constexpr float SEEN = 0.5f;			   // px on the screen, of half the thinnest: no string is lost
	constexpr float LIGHTER = 0.4f;			   // than a plate of the same metal: it catches the light
}

Strand::Strand(const BodySketch &s, const ui::StringPose &posed, Spot from, Spot to, float room, float most) : sheet(s), string(posed), bridge(from), end(to), thickest(most)
{
	const auto way = end - bridge;
	across = Spot(-way.y, way.x) * (room / juce::jmax(1e-3f, way.getDistanceFromOrigin()));
}

Spot Strand::at(float along, float swing) const
{
	const float place = along / string.speaking;
	if (string.energy <= 0.0f || place >= 1.0f)
		return still(along);
	const float pace = beat(sheet.pose) * string.pace;
	const float first = sway(sheet.pose, pace * 0.8f), third = sway(sheet.pose, pace * 1.3f);
	// A force pushes a string aside by as much as it is long.
	const float aside = string.energy * string.speaking * (std::sin(HALF_TURN * place) * first + 0.3f * std::sin(3.0f * HALF_TURN * place) * third);
	return still(along) + across * (swing * aside);
}

float Strand::half() const { return juce::jmax(juce::jmin(thickest, (THIN + (THICK - THIN) * sheet.pose.thickness) * string.gauge), SEEN / sheet.placed().getScaleFactor()); }

juce::Colour Strand::metal() const { return (sheet.pose.strings.ownMetal ? BodySketch::colourOf(string.laid.metal) : sheet.matter).brighter(LIGHTER); }

Path Strand::shape() const
{
	const float wide = half();
	if (string.energy > 0.0f)
		return Ribbon([this](float along) { return at(along); }, [wide](float) { return wide; }).outline();
	const auto side = across * (wide / juce::jmax(1e-3f, across.getDistanceFromOrigin()));
	return poly({bridge - side, end - side, end + side, bridge + side}, true);
}

void Strand::draw(BodySketch &s, const juce::AffineTransform &turned, float presence, bool echoes) const
{
	const auto trace = [&](float swing, float alpha, juce::Colour colour)
	{
		auto line = Ribbon([this, swing](float along) { return at(along, swing); }, [](float) { return 1.0f; }).inner(0.0f);
		line.applyTransform(turned);
		s.line(std::move(line), 1.0f, alpha, colour);
	};
	const bool moves = string.energy > 0.0f;
	if (moves && echoes)
		for (float swing : {-1.0f, -0.5f, 0.5f})
			trace(swing, 0.45f, s.pose.colour);
	auto wire = shape();
	wire.applyTransform(turned);
	s.fill(std::move(wire), presence + (1.0f - presence) * juce::jmin(1.0f, 2.0f * string.energy), metal());
	if (moves && echoes)
		trace(1.0f, 0.7f, juce::Colours::white);
}
