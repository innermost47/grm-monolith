// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/Popover.h"
#include "models/window/ui.hpp"
#include "style/MenuPlace.h"
#include "style/Textures.h"

namespace { constexpr int EDGE = 8, APART = 6; constexpr float CORNER = 24.0f; }

Popover::Popover(juce::Component &from, std::unique_ptr<juce::Component> content, Side side) : origin(&from), held(std::move(content)), wanted(side)
{
	setName("Popover");
	addAndMakeVisible(*held);
	setWantsKeyboardFocus(true);
	if (auto *window = ui::popupParent(from))
	{
		window->addAndMakeVisible(this);
		setBounds(window->getLocalBounds());
	}
	if (isShowing())
		grabKeyboardFocus();
}

void Popover::parentSizeChanged()
{
	if (auto *window = getParentComponent())
		setBounds(window->getLocalBounds());
}

// On the side that was asked, or on the other when there is more room, never out of the window.
juce::Rectangle<int> Popover::panel() const
{
	const auto size = held->getLocalBounds().expanded(PADDING);
	const auto window = getLocalBounds().reduced(EDGE);
	const auto anchor = origin != nullptr ? getLocalArea(origin.getComponent(), origin->getLocalBounds()) : window.withSizeKeepingCentre(0, 0);
	const int needed = size.getHeight() + APART, above = anchor.getY() - window.getY(), below = window.getBottom() - anchor.getBottom();
	const bool under = wanted == Side::Under ? below >= juce::jmin(needed, above) : above < juce::jmin(needed, below);
	const auto place = size.withPosition(anchor.getCentreX() - size.getWidth() / 2, under ? anchor.getBottom() + APART : anchor.getY() - APART - size.getHeight());
	return place.constrainedWithin(window);
}

void Popover::resized() { held->setTopLeftPosition(panel().getPosition().translated(PADDING, PADDING)); }

void Popover::paint(juce::Graphics &g)
{
	const auto area = panel().toFloat();
	juce::Path shape;
	shape.addRoundedRectangle(area, CORNER);
	juce::DropShadow(juce::Colour(ui::palette().obsidian).withAlpha(0.7f), 24, {0, 6}).drawForPath(g, shape);
	Textures::fillPanel(g, area, juce::Colour(ui::palette().charcoalLight), Textures::getInstance().cloth(), CORNER);
	g.setColour(juce::Colour(ui::palette().mediumGrey).withAlpha(0.45f));
	g.strokePath(shape, juce::PathStrokeType(1.0f));
}

void Popover::mouseDown(const juce::MouseEvent &e)
{
	if (!panel().contains(e.getPosition()))
		close();
}

bool Popover::keyPressed(const juce::KeyPress &key)
{
	if (key != juce::KeyPress::escapeKey)
		return false; // the window has its own
	close();
	return true;
}
