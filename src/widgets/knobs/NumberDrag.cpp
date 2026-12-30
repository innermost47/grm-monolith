// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/NumberDrag.h"
#include "models/window/ui.hpp"

namespace { constexpr int PIXELS = 12; constexpr float CORNER = 7.0f, WIDE = 9.0f, HIGH = 4.0f; } // px for one; an arrow

NumberDrag::NumberDrag(const juce::String &name)
{
	text.setName(name);
	text.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	text.setJustificationType(juce::Justification::centred);
	text.setBorderSize({});
	text.setInterceptsMouseClicks(false, true);
	text.onTextChange = [this] { if (onType) onType(text.getText()); };
	addAndMakeVisible(text);
	setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
}

void NumberDrag::show(const juce::String &now)
{
	if (!text.isBeingEdited())
		text.setText(now, juce::dontSendNotification);
}

void NumberDrag::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto area = getLocalBounds().toFloat();
	const bool awake = isEnabled() && isMouseOverOrDragging(true);
	g.setColour(juce::Colour(awake ? p.charcoalLight : p.charcoalDark));
	g.fillRoundedRectangle(area, CORNER);
	if (!awake)
		return;
	const auto arrow = [&](float tip, float foot)
	{
		juce::Path way;
		const float x = area.getCentreX();
		way.addTriangle(x, tip, x + 0.5f * WIDE, foot, x - 0.5f * WIDE, foot);
		g.fillPath(way);
	};
	g.setColour(juce::Colour(p.warmWhite));
	arrow(2.0f, 2.0f + HIGH);
	arrow(area.getBottom() - 2.0f, area.getBottom() - 2.0f - HIGH);
}

void NumberDrag::pull(int by, bool done)
{
	if (onPull)
		onPull(by, done);
}

void NumberDrag::mouseDown(const juce::MouseEvent &e)
{
	pulled = 0;
	pulling = false;
	if (e.getNumberOfClicks() == 1)
		repaint();
}

void NumberDrag::mouseDrag(const juce::MouseEvent &e)
{
	const int by = -e.getDistanceFromDragStartY() / PIXELS;
	if (by == pulled)
		return;
	pulling = true;
	pull(pulled = by, false);
}

void NumberDrag::mouseUp(const juce::MouseEvent &e)
{
	if (std::exchange(pulling, false))
		pull(pulled, true);
	else if (e.mouseWasClicked() && e.getNumberOfClicks() == 1)
		if (const int y = e.getPosition().y; y < ARROW || y >= getHeight() - ARROW)
			pull(y < ARROW ? 1 : -1, true);
	repaint();
}

void NumberDrag::mouseDoubleClick(const juce::MouseEvent &e)
{
	if (const int y = e.getPosition().y; y < ARROW || y >= getHeight() - ARROW)
		pull(y < ARROW ? 1 : -1, true); // two quick clicks on an arrow are two
	else
		text.showEditor();
}

void NumberDrag::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &wheel)
{
	if (const int way = turns.steps(wheel); way != 0)
		pull(way, true);
}
