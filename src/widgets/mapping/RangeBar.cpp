// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/RangeBar.h"
#include "models/window/ui.hpp"
#include "style/BrushStroke.h"

namespace
{
	constexpr float HANDLE = 6.0f, LINE = 2.0f, THICK = 5.0f, MARK = 3.0f, ARROW = 5.0f, TOGETHER = 0.02f; // px, px, px, px, px, of the travel
}

RangeBar::RangeBar(const juce::String &name, juce::Colour itsColour) : colour(itsColour)
{
	setName(name);
	setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
	setTooltip("How far the control goes. An end can be pulled; a double-click gives the whole travel.");
}

RangeBar::~RangeBar() { hold(false); }

float RangeBar::xOf(float share) const { return HANDLE + share * (static_cast<float>(getWidth()) - 2.0f * HANDLE); }
float RangeBar::shareAt(float x) const { return juce::jlimit(0.0f, 1.0f, (x - HANDLE) / juce::jmax(1.0f, static_cast<float>(getWidth()) - 2.0f * HANDLE)); }

void RangeBar::show(const Range &range)
{
	if (range == shown)
		return;
	shown = range;
	repaint();
}

void RangeBar::place(float share)
{
	if (std::abs(share - now) * static_cast<float>(getWidth()) < 0.25f)
		return;
	now = share;
	repaint();
}

void RangeBar::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const float y = 0.5f * static_cast<float>(getHeight()), low = xOf(shown.low), high = xOf(shown.high);
	g.setColour(juce::Colour(p.mediumGrey).withAlpha(0.4f));
	g.fillPath(BrushStroke::line({xOf(0.0f), y}, {xOf(1.0f), y}, LINE));
	g.setColour(colour);
	if (high - low > 1.0f)
		g.fillPath(BrushStroke::line({low, y}, {high, y}, THICK));
	if (high - low > 5.0f * ARROW)
	{
		const float way = shown.reversed ? -ARROW : ARROW, middle = 0.5f * (low + high);
		juce::Path arrow;
		arrow.addTriangle(middle + way, y, middle - way, y - ARROW - 1.0f, middle - way, y + ARROW + 1.0f);
		g.fillPath(arrow);
	}
	for (const float x : {low, high})
		g.fillEllipse(juce::Rectangle<float>(2.0f * HANDLE, 2.0f * HANDLE).withCentre({x, y}));
	g.setColour(juce::Colour(p.warmWhite));
	g.fillEllipse(juce::Rectangle<float>(2.0f * MARK, 2.0f * MARK).withCentre({xOf(now), y}));
}

void RangeBar::hold(bool held)
{
	if (!held && pulled == End::None)
		return;
	if (!held)
		pulled = End::None;
	if (onHold)
		onHold(held);
}

void RangeBar::mouseDown(const juce::MouseEvent &e)
{
	if (!e.mods.isLeftButtonDown())
		return;
	const float fromLow = std::abs(e.position.x - xOf(shown.low)), fromHigh = std::abs(e.position.x - xOf(shown.high));
	undecided = shown.high - shown.low < TOGETHER;
	pulled = fromLow < fromHigh ? End::Low : End::High;
	hold(true);
}

void RangeBar::mouseDrag(const juce::MouseEvent &e)
{
	if (pulled == End::None || (undecided && e.getDistanceFromDragStartX() == 0))
		return;
	if (std::exchange(undecided, false))
		pulled = e.getDistanceFromDragStartX() < 0 ? End::Low : End::High;
	auto range = shown;
	const float at = shareAt(e.position.x);
	(pulled == End::Low ? range.low : range.high) = pulled == End::Low ? juce::jmin(at, range.high) : juce::jmax(at, range.low);
	show(range);
	if (onPull)
		onPull(range);
}

void RangeBar::mouseUp(const juce::MouseEvent &) { hold(false); }

void RangeBar::mouseDoubleClick(const juce::MouseEvent &)
{
	show({0.0f, 1.0f, shown.reversed});
	if (onPull)
		onPull(shown);
}
