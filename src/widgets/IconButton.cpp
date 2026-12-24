// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "IconButton.h"

IconButton::IconButton(ui::IconId iconToShow, const juce::String& tooltip, Behaviour behaviour,
	std::optional<ui::IconId> iconToShowWhenOn)
	: juce::Button(tooltip), icon(iconToShow), iconWhenOn(iconToShowWhenOn)
{
	jassert(tooltip.isNotEmpty());
	setTooltip(tooltip);
	setClickingTogglesState(behaviour == Behaviour::toggle);
}

IconId IconButton::getShownIcon() const
{
	return getToggleState() != waiting && iconWhenOn.has_value() ? *iconWhenOn : icon;
}

void IconButton::setWaiting(bool isWaiting, bool nowLit)
{
	if ((std::exchange(waiting, isWaiting) != isWaiting) | (std::exchange(lit, nowLit) != nowLit))
		repaint();
}

juce::String IconButton::getTooltip() { return juce::Button::getTooltip() + (moreTip ? moreTip() : juce::String()); }

void IconButton::mouseDown(const juce::MouseEvent &e)
{
	inMenu = onMenu != nullptr && e.mods.isPopupMenu();
	if (inMenu)
		onMenu();
	else
		juce::Button::mouseDown(e);
}

void IconButton::mouseDrag(const juce::MouseEvent &e)
{
	if (!inMenu)
		juce::Button::mouseDrag(e);
}

void IconButton::mouseUp(const juce::MouseEvent &e)
{
	if (!std::exchange(inMenu, false))
		juce::Button::mouseUp(e);
}

void IconButton::paintButton(juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown)
{
	if (auto* methods = dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel()))
		methods->drawIconButton(g, *this, shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
}
