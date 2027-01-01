// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/RoundButton.h"
#include "models/window/ui.hpp"

RoundButton::RoundButton(const juce::String &name) : juce::Button(name) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }

void RoundButton::paintButton(juce::Graphics &g, bool over, bool down)
{
	const auto &p = ui::palette();
	const float side = static_cast<float>(juce::jmin(getWidth(), getHeight())), strength = isEnabled() ? 1.0f : 0.35f;
	const auto area = getLocalBounds().toFloat().withSizeKeepingCentre(side, side).reduced(1.5f);
	const juce::Colour red(p.terracotta);
	g.setColour(juce::Colour(p.charcoalLight).brighter(over && isEnabled() ? 0.12f : 0.0f));
	g.fillEllipse(area);
	g.setColour((getToggleState() ? red : juce::Colour(p.mediumGrey)).withAlpha(0.8f * strength));
	g.drawEllipse(area, 1.6f);
	g.setColour((down ? red.darker(0.2f) : red).withMultipliedAlpha(strength));
	const auto heart = area.withSizeKeepingCentre(0.46f * side, 0.46f * side);
	if (getToggleState())
		g.fillRoundedRectangle(heart.reduced(0.04f * side), 0.07f * side);
	else
		drawHeart(g, heart);
}
