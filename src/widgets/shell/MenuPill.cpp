// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/MenuPill.h"
#include "models/window/ui.hpp"
#include "style/IconLibrary.h"

MenuPill::MenuPill(const juce::String &name) : juce::Button(name), ink(ui::palette().warmWhite)
{
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	setTriggeredOnMouseDown(true);
}

void MenuPill::setChoice(const juce::String &text, const std::string &iconFile)
{
	if (text == choice && iconFile == icon)
		return;
	choice = text;
	icon = iconFile;
	setTitle(getName() + ": " + text);
	repaint();
}

void MenuPill::setStar(bool shown)
{
	if (std::exchange(star, shown) != shown)
		repaint();
}

void MenuPill::setInk(juce::Colour colour)
{
	if (std::exchange(ink, colour) != colour)
		repaint();
}

std::unique_ptr<juce::Drawable> MenuPill::menuIcon(const std::string &iconFile)
{
	const auto *found = IconLibrary::getInstance().find(iconFile);
	if (found == nullptr || found->outline.isEmpty())
		return nullptr;
	auto drawable = std::make_unique<juce::DrawablePath>();
	drawable->setPath(found->outline);
	drawable->setFill(juce::Colour(ui::palette().warmWhite));
	return drawable;
}

void MenuPill::paintButton(juce::Graphics &g, bool highlighted, bool down)
{
	auto area = getLocalBounds().toFloat();
	auto fill = juce::Colour(ui::palette().charcoalLight);
	if (highlighted || down)
		fill = fill.brighter(down ? 0.2f : 0.1f);
	const float alpha = isEnabled() ? 1.0f : 0.4f;
	g.setColour(fill.withMultipliedAlpha(alpha));
	g.fillRoundedRectangle(area, juce::jmin(ui::CONTROL_CORNER, area.getHeight() * 0.5f));
	const auto &icons = IconLibrary::getInstance();
	area.reduce(juce::jmin(9.0f, area.getWidth() * 0.1f), 0.0f);
	const float side = juce::jmin(18.0f, area.getHeight() - 8.0f);
	if (!icon.empty())
	{
		icons.draw(g, icon, area.removeFromLeft(side).withSizeKeepingCentre(side, side), ink.withMultipliedAlpha(alpha));
		area.removeFromLeft(7.0f);
	}
	const bool caret = area.getWidth() > 50.0f;
	if (caret)
		icons.draw(g, ui::IconId::caretDown, area.removeFromRight(12.0f).withSizeKeepingCentre(11.0f, 11.0f), juce::Colour(ui::palette().mediumGrey).withMultipliedAlpha(alpha));
	const juce::Font font(juce::FontOptions(ui::Typography{}.regular));
	g.setFont(font);
	if (star)
	{
		const auto place = area.removeFromRight(STAR);
		g.setColour(juce::Colour(ui::palette().gold).withMultipliedAlpha(alpha));
		g.drawText("*", place.withX(juce::jmin(place.getX(), area.getX() + juce::GlyphArrangement::getStringWidth(font, choice) + 2.0f)), juce::Justification::centred, false);
	}
	g.setColour(ink.withMultipliedAlpha(alpha));
	g.drawFittedText(choice, area.toNearestInt(), caret || !icon.empty() ? juce::Justification::centredLeft : juce::Justification::centred, 1, 0.7f);
}
