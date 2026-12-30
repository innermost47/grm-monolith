// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/DockGrip.h"
#include "models/window/ui.hpp"
#include "style/BrushStroke.h"

namespace
{
	constexpr float MARK = 74.0f, THICK = 4.5f;
}

DockGrip::DockGrip()
{
	setTooltip("This edge is pulled to share the height. Double-click: the usual share.");
	setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
}

void DockGrip::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const bool held = isMouseOverOrDragging();
	const auto centre = getLocalBounds().toFloat().getCentre();
	const float thick = juce::jmin(THICK, 0.45f * static_cast<float>(getHeight()));
	const float half = 0.5f * MARK * (held ? 1.5f : 1.0f);
	g.setColour(held ? juce::Colour(p.gold) : juce::Colour(p.mediumGrey).withAlpha(0.55f));
	g.fillPath(BrushStroke::line(centre.translated(-half, 0.0f), centre.translated(half, 0.0f), thick));
}

float DockGrip::height(const juce::MouseEvent &e) const
{
	auto *window = findParentComponentOfClass<juce::AudioProcessorEditor>();
	return e.getEventRelativeTo(window != nullptr ? window : getTopLevelComponent()).position.y;
}

void DockGrip::mouseDown(const juce::MouseEvent &e)
{
	taken = height(e);
	if (onTake)
		onTake();
	repaint();
}

void DockGrip::mouseDrag(const juce::MouseEvent &e)
{
	if (onPull && e.mouseWasDraggedSinceMouseDown())
		onPull(juce::roundToInt(taken - height(e)));
}

void DockGrip::mouseDoubleClick(const juce::MouseEvent &)
{
	if (onDoubleClick)
		onDoubleClick();
}
