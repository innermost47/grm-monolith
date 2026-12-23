// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhraseBoard.h"
#include <cmath>
#include "../models/ui.hpp"
#include "PhrasePainter.h"

namespace { constexpr double ZOOM_PER_NOTCH = 1.6, SCROLL_PER_NOTCH = 0.5; }

PhraseBoard::PhraseBoard(PhraseSheet &shared) : sheet(shared) { setWantsKeyboardFocus(true); }

void PhraseBoard::follow()
{
	frame.start = sheet.view().start;
	frame.end = sheet.view().end;
	repaint();
}

void PhraseBoard::resized()
{
	const auto area = plotArea();
	frame.area = area.reduced(0.0f, juce::jmin(5.0f, area.getHeight() * 0.1f));
}

void PhraseBoard::movePlayhead()
{
	const double now = sheet.playhead();
	if (now == drawnPlayhead)
		return;
	for (const double at : {drawnPlayhead, now})
		if (at >= 0.0)
			repaint(juce::Rectangle<float>(frame.x(at) - 2.0f, 0.0f, 5.0f, static_cast<float>(getHeight())).getSmallestIntegerContainer());
	drawnPlayhead = now;
}

void PhraseBoard::paint(juce::Graphics &g)
{
	const auto &palette = ui::palette();
	const auto &p = sheet.drawn();
	const auto plot = plotArea();
	g.setColour(juce::Colour(palette.charcoalDark));
	g.fillRect(getLocalBounds());
	paintUnder(g);
	PhrasePainter::grid(g, frame, sheet.grid(), sheet.snap);
	g.setColour(juce::Colour(palette.obsidian).withAlpha(0.6f));
	if (const float end = frame.x(p.length); end < plot.getRight())
		g.fillRect(plot.withLeft(end));
	if (sheet.view().hasSelection())
	{
		g.setColour(juce::Colour(palette.warmWhite).withAlpha(0.10f));
		g.fillRect(plot.withLeft(frame.x(sheet.view().selectionStart)).withRight(frame.x(sheet.view().selectionEnd)));
	}
	paintBoard(g);
	if (drawnPlayhead >= 0.0)
	{
		g.setColour(juce::Colour(sheet.recording ? palette.terracotta : palette.gold));
		g.fillRect(frame.x(drawnPlayhead) - 0.75f, 0.0f, 1.5f, static_cast<float>(getHeight()));
	}
}

void PhraseBoard::pan(const juce::MouseEvent &e)
{
	const double by = frame.quarters(e.position.x - grab.x);
	grab = e.position;
	sheet.setView(sheet.view().start - by, sheet.view().end - by);
}

void PhraseBoard::tell(juce::Point<float> position)
{
	if (onReadout)
		onReadout(getLocalBounds().toFloat().contains(position)
			? PhrasePainter::position(std::max(0.0, frame.time(position.x)), sheet.grid()) + "   " + describe(position) : juce::String());
}

void PhraseBoard::mouseMove(const juce::MouseEvent &e) { tell(e.position); }

void PhraseBoard::mouseExit(const juce::MouseEvent &)
{
	if (onReadout)
		onReadout({});
}

void PhraseBoard::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	const auto &view = sheet.view();
	const double span = view.end - view.start;
	if (e.mods.isCommandDown())
	{
		// The moment under the pointer stays there.
		const double at = frame.time(e.position.x), share = (at - view.start) / span;
		const double zoomed = juce::jmin(span * std::pow(ZOOM_PER_NOTCH, -4.0 * wheel.deltaY), juce::jmax(span, sheet.drawn().length * 1.05));
		sheet.setView(at - share * zoomed, at + (1.0 - share) * zoomed);
		return;
	}
	const double by = -(std::abs(wheel.deltaX) > std::abs(wheel.deltaY) ? wheel.deltaX : wheel.deltaY) * SCROLL_PER_NOTCH * span;
	sheet.setView(view.start + by, view.end + by);
}
