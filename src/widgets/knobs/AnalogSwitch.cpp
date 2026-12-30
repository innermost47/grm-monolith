// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/AnalogSwitch.h"

namespace
{
	constexpr float ASPECT = 1.9f; // width / height of the slot
	constexpr float DISABLED_ALPHA = 0.35f;
}

AnalogSwitch::AnalogSwitch(juce::Colour accentColour) : juce::Button({}), accent(accentColour)
{
	setClickingTogglesState(true);
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void AnalogSwitch::paintButton(juce::Graphics &g, bool shouldDrawButtonAsHighlighted, bool)
{
	const auto area = getLocalBounds().toFloat().reduced(1.0f);
	const float height = juce::jmin(area.getHeight(), area.getWidth() / ASPECT), radius = 0.5f * height;
	const auto slot = area.withSizeKeepingCentre(height * ASPECT, height);
	const bool on = getToggleState();
	const float alpha = isEnabled() ? 1.0f : DISABLED_ALPHA;

	auto fill = on ? accent : juce::Colour(palette.darkGrey).darker(0.3f);
	if (shouldDrawButtonAsHighlighted && isEnabled())
		fill = fill.brighter(0.12f);
	g.setColour(fill.withMultipliedAlpha(alpha));
	g.fillRoundedRectangle(slot, radius);
	const auto button = slot.withWidth(height).withX(on ? slot.getRight() - height : slot.getX()).reduced(height * 0.13f);
	g.setColour(juce::Colour(on ? palette.warmWhite : palette.mediumGrey).withMultipliedAlpha(alpha));
	g.fillEllipse(button);
}
