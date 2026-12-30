// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/phrase/PhraseBoard.h"
#include "models/window/ui.hpp"
#include "widgets/rolls/phrase/PhrasePainter.h"
#include "widgets/keys/Wheel.h"
#include "style/IconLibrary.h"

namespace { constexpr double CLOSER = 1.55, ALONG = 0.12, UP = 0.25; } // for a notch: the zoom, the share of what is in sight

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
	if (displaysLock())
	{
		juce::Graphics::ScopedSaveState save(g);
		g.reduceClipRegion(plot.toNearestInt());
		constexpr float spacing = 18.0f;
		g.setColour(juce::Colour(palette.goldLight).withAlpha(0.09f));
		const auto clip = g.getClipBounds().toFloat();
		const float first = spacing * std::floor((clip.getX() - plot.getHeight()) / spacing);
		for (float left = first; left < clip.getRight(); left += spacing)
			g.drawLine(left, plot.getBottom(), left + plot.getHeight(), plot.getY());
		const bool compact = plot.getHeight() < 36.0f || plot.getWidth() < 120.0f;
		auto badge = plot.reduced(3.0f).removeFromBottom(20.0f).removeFromRight(compact ? 20.0f : 68.0f);
		g.setColour(juce::Colour(palette.obsidian).withAlpha(0.88f));
		g.fillRoundedRectangle(badge, 5.0f);
		const juce::Colour ink(palette.goldLight);
		IconLibrary::getInstance().draw(g, ui::IconId::lockClosed, badge.removeFromLeft(20.0f).reduced(3.0f), ink);
		if (!compact)
		{
			g.setColour(ink);
			g.setFont(juce::FontOptions(ui::Typography{}.small));
			g.drawText("Locked", badge, juce::Justification::centredLeft);
		}
	}
	if (drawnPlayhead >= 0.0)
	{
		g.setColour(juce::Colour(sheet.recording ? palette.terracotta : palette.gold));
		g.fillRect(frame.x(drawnPlayhead) - 0.75f, 0.0f, 1.5f, static_cast<float>(getHeight()));
	}
}

bool PhraseBoard::keyPressed(const juce::KeyPress &key)
{
	const auto mods = key.getModifiers();
	if (mods.isCommandDown() || mods.isCtrlDown() || mods.isAltDown())
		return false;
	const auto c = key.getTextCharacter();
	const bool plus = c == '+' || key == juce::KeyPress::numberPadAdd || key.getKeyCode() == '+';
	if (!plus && c != '-' && key != juce::KeyPress::numberPadSubtract && key.getKeyCode() != '-')
		return false;
	zoom(frame.area.getCentreX(), plus ? CLOSER : 1.0 / CLOSER);
	return true;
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

void PhraseBoard::zoom(float x, double factor)
{
	const auto &view = sheet.view();
	const double span = view.end - view.start, at = frame.time(x), share = (at - view.start) / span;
	const double zoomed = juce::jmin(span / factor, juce::jmax(span, sheet.drawn().length * 1.05));
	sheet.setView(at - share * zoomed, at + (1.0 - share) * zoomed);
}

void PhraseBoard::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	if (e.mods.isCommandDown())
		return zoom(e.position.x, Wheel::closer(wheel.deltaY, CLOSER));
	// Two fingers go both ways at once. Where nothing goes up, or with Shift, a wheel runs along time.
	const bool sideways = e.mods.isShiftDown() || !climb(UP * Wheel::notches(wheel.deltaY));
	const double notches = Wheel::notches(wheel.deltaX + (sideways ? wheel.deltaY : 0.0f));
	if (notches == 0.0)
		return;
	const auto &view = sheet.view();
	const double by = -ALONG * notches * (view.end - view.start);
	sheet.setView(view.start + by, view.end + by);
}
