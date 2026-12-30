// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/gestures/TargetSwitch.h"
#include "models/window/ui.hpp"
#include "style/IconLibrary.h"

namespace { constexpr float ICON = 20.0f, LAMP = 10.0f, GAP = 8.0f; }

TargetSwitch::TargetSwitch(int module, const juce::String &text, const std::string &iconFile) : juce::Button(text), own(module), label(text), icon(iconFile)
{
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void TargetSwitch::setLamp(int module)
{
	if (std::exchange(lamp, module) != module)
		repaint();
}

void TargetSwitch::paintButton(juce::Graphics &g, bool highlighted, bool down)
{
	const auto &p = ui::palette();
	const bool on = getToggleState();
	const float alpha = isEnabled() ? 1.0f : 0.45f;
	auto area = getLocalBounds().toFloat();
	if (on || highlighted || down)
	{
		g.setColour(on ? ui::moduleWell(own) : juce::Colour(p.charcoalDark).withAlpha(0.6f));
		g.fillRoundedRectangle(area, ui::CONTROL_CORNER);
	}
	area.reduce(GAP, 0.0f);
	const auto place = area.removeFromRight(LAMP).withSizeKeepingCentre(LAMP, LAMP);
	g.setColour(lamp >= 0 ? ui::moduleColour(lamp).withMultipliedAlpha(alpha) : juce::Colour(p.darkGrey));
	g.fillEllipse(place);
	const auto ink = (on ? ui::moduleInk(own) : juce::Colour(p.warmWhite)).withMultipliedAlpha(alpha);
	IconLibrary::getInstance().draw(g, icon, area.removeFromLeft(ICON).withSizeKeepingCentre(ICON, ICON), ink);
	g.setColour(ink);
	g.setFont(juce::FontOptions(ui::Typography{}.regular, on ? juce::Font::bold : juce::Font::plain));
	g.drawFittedText(label, area.withTrimmedLeft(GAP).withTrimmedRight(GAP).toNearestInt(), juce::Justification::centredLeft, 1, 0.7f);
}
