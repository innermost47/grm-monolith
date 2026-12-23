// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "LoopDial.h"
#include <cmath>
#include "../models/ui.hpp"
#include "../style/BrushArc.h"

namespace
{
	constexpr float EDGE = 4.0f, TRACK = 3.0f, SEEN = 4.5f, BETWEEN = 3.0f; // px: around the ring, its width, that of what is in sight, between two parts
	constexpr float STROKE = 9.0f;											 // the size of the brush, as BrushArc takes it
	constexpr int TELLS_ALL = 36;											 // px: with less, the bar alone, large enough to be read
	constexpr int MOST_PARTS = 16;											 // cut in the ring; beyond, it is whole
	constexpr float TURN = juce::MathConstants<float>::twoPi;
}

LoopDial::LoopDial(juce::Colour ink) : colour(ink) {}

void LoopDial::show(const instrument::LoopFace &now)
{
	if (now == face)
		return;
	face = now;
	repaint();
}

float LoopDial::radius() const { return 0.5f * static_cast<float>(juce::jmin(getWidth(), getHeight())) - EDGE; }

juce::Point<float> LoopDial::placeOf(double share) const
{
	return getLocalBounds().toFloat().getCentre().getPointOnCircumference(radius(), static_cast<float>(share) * TURN);
}

void LoopDial::arc(juce::Graphics &g, double from, double to, float width, juce::Colour ink) const
{
	const auto middle = getLocalBounds().toFloat().getCentre();
	juce::Path path;
	path.addCentredArc(middle.x, middle.y, radius(), radius(), 0.0f, static_cast<float>(from) * TURN, static_cast<float>(to) * TURN, true);
	g.setColour(ink);
	g.strokePath(path, juce::PathStrokeType(width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void LoopDial::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const int parts = face.parts > MOST_PARTS ? 1 : face.parts;
	const double gap = parts > 1 ? 0.5 * (BETWEEN + TRACK) / (TURN * radius()) : 0.0;
	for (int i = 0; i < parts; ++i)
		arc(g, static_cast<double>(i) / parts + gap, static_cast<double>(i + 1) / parts - gap, TRACK, juce::Colour(p.darkGrey));
	if (face.to - face.from < 1.0)
		arc(g, face.from + gap, juce::jmax(face.from + gap, face.to - gap), SEEN, colour.withAlpha(0.45f));
	if (face.at >= 0.0)
	{
		BrushArc brush;
		brush.centre = getLocalBounds().toFloat().getCentre();
		brush.radius = STROKE;
		brush.distance = radius();
		brush.end = TURN;
		g.setColour(colour);
		g.fillPath(brush.stroke(static_cast<float>(face.at)));
	}
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.small, juce::Font::bold));
	g.drawFittedText(face.bars > 1 && getWidth() >= TELLS_ALL ? juce::String(face.bar) + "/" + juce::String(face.bars) : juce::String(face.bar), getLocalBounds().reduced(juce::roundToInt(EDGE + SEEN)), juce::Justification::centred, 1, 0.6f);
}

void LoopDial::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu())
	{
		if (onMenu)
			onMenu();
		return;
	}
	const double angle = getLocalBounds().toFloat().getCentre().getAngleToPoint(e.position) / static_cast<double>(TURN); // from the top, clockwise
	if (onPick)
		onPick(angle - std::floor(angle));
}

void LoopDial::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &wheel)
{
	if (wheel.isInertial)
		return;
	if (const int way = turns.steps(wheel); way != 0 && onTurn)
		onTurn(-way);
}
