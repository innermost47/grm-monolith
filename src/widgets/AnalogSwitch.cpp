// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "AnalogSwitch.h"

namespace
{
	constexpr float BEZEL_ASPECT = 2.2f;	// width / height of the switch body
	constexpr float LAMP_GAP = 6.0f;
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
	const float height = area.getHeight();
	const float lampSide = height * 0.45f;
	const float bezelWidth = height * BEZEL_ASPECT;
	const float total = bezelWidth + LAMP_GAP + lampSide;

	auto row = area.withSizeKeepingCentre(juce::jmin(total, area.getWidth()), height);
	const auto bezel = row.removeFromLeft(bezelWidth);
	row.removeFromLeft(LAMP_GAP);

	const float alpha = isEnabled() ? 1.0f : DISABLED_ALPHA;
	g.beginTransparencyLayer(alpha);
	drawLever(g, bezel, getToggleState(), shouldDrawButtonAsHighlighted && isEnabled());
	drawLamp(g, row.withSizeKeepingCentre(lampSide, lampSide), getToggleState());
	g.endTransparencyLayer();
}

void AnalogSwitch::drawLever(juce::Graphics &g, juce::Rectangle<float> bezel, bool on, bool highlighted) const
{
	const float radius = bezel.getHeight() * 0.5f;

	// Bezel: a dark plate with a recessed slot.
	g.setColour(juce::Colour(palette.obsidian));
	g.fillRoundedRectangle(bezel, radius);
	g.setColour(juce::Colour(palette.darkGrey).withAlpha(highlighted ? 1.0f : 0.7f));
	g.drawRoundedRectangle(bezel.reduced(0.5f), radius, 1.0f);

	const auto slot = bezel.reduced(radius * 0.55f, radius * 0.7f);
	g.setColour(juce::Colour(palette.charcoalDark).darker(0.4f));
	g.fillRoundedRectangle(slot, slot.getHeight() * 0.5f);

	// Lever: a chrome bat seen from above, thrown to one side of its pivot.
	const auto pivot = bezel.getCentre();
	const float throwX = (on ? 1.0f : -1.0f) * (bezel.getWidth() * 0.5f - radius);
	const juce::Point<float> tip(pivot.x + throwX, pivot.y);
	const float shaft = radius * 0.32f;

	juce::Path stem;
	stem.startNewSubPath(pivot);
	stem.lineTo(tip);
	g.setColour(juce::Colour(palette.steelGrey).darker(0.3f));
	g.strokePath(stem, juce::PathStrokeType(shaft * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

	const float knob = radius * 0.78f;
	const auto knobArea = juce::Rectangle<float>(knob * 2.0f, knob * 2.0f).withCentre(tip);
	g.setGradientFill(juce::ColourGradient(juce::Colour(palette.warmWhite), knobArea.getTopLeft(),
										   juce::Colour(palette.mutedSteel), knobArea.getBottomRight(), false));
	g.fillEllipse(knobArea);
	g.setColour(juce::Colour(palette.obsidian).withAlpha(0.6f));
	g.drawEllipse(knobArea, 0.8f);

	g.setColour(juce::Colour(palette.mutedSteel));
	g.fillEllipse(juce::Rectangle<float>(shaft * 2.4f, shaft * 2.4f).withCentre(pivot));
}

void AnalogSwitch::drawLamp(juce::Graphics &g, juce::Rectangle<float> area, bool lit) const
{
	if (lit)
	{
		g.setColour(accent.withAlpha(0.25f));
		g.fillEllipse(area.expanded(area.getWidth() * 0.45f));
	}
	g.setColour(lit ? accent : juce::Colour(palette.charcoalLight));
	g.fillEllipse(area);
	g.setColour(juce::Colour(palette.obsidian).withAlpha(0.8f));
	g.drawEllipse(area, 0.8f);
}
