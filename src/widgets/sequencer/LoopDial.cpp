// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/LoopDial.h"
#include <cmath>
#include "models/window/ui.hpp"
#include "style/BrushArc.h"

namespace
{
	constexpr float EDGE = 3.0f, ROOM = 3.0f, TRACK = 3.0f, SEEN = 4.5f, BETWEEN = 3.0f; // px: around the ring, between it and the ornament, its width, that of what is in sight, between two parts
	constexpr float STROKE = 9.0f;											 // the size of the brush, as BrushArc takes it
	constexpr int TELLS = 42;												 // px: with less, the ring alone says where it is
	constexpr int MOST_PARTS = 16;											 // cut in the ring; beyond, it is whole
	constexpr float MOUTH = static_cast<float>(Inlay::DIAL.mouth);
	constexpr float TURN = juce::MathConstants<float>::twoPi;
}

LoopDial::LoopDial(UiContext &context, int module) : colour(ui::moduleColour(module)), ornament(context, module, FeelOrnament::Cut(Inlay::SEAL))
{
	ornament.setInterceptsMouseClicks(false, false);
	addAndMakeVisible(ornament);
}

bool LoopDial::tells() const { return face.parts > 0 && juce::jmin(getWidth(), getHeight()) >= TELLS; }

void LoopDial::resized()
{
	const float inside = 2.0f * (radius() - ROOM) / static_cast<float>(instrument::light::OrnamentFigure::OUTER);
	ornament.setBounds(juce::Rectangle<float>(inside, inside).withCentre(getLocalBounds().toFloat().getCentre()).toNearestInt());
	ornament.setCut(tells() ? Inlay::DIAL : Inlay::SEAL);
}

void LoopDial::show(const instrument::LoopFace &now)
{
	if (now == face)
		return;
	face = now;
	ornament.turnTo(juce::jmax(0.0, face.at));
	ornament.setCut(tells() ? Inlay::DIAL : Inlay::SEAL);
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
	if (!tells())
		return;
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.small, juce::Font::bold));
	g.drawFittedText(face.bars > 1 ? juce::String(face.bar) + "/" + juce::String(face.bars) : juce::String(face.bar), ornament.getBounds().toFloat().withSizeKeepingCentre(MOUTH * static_cast<float>(ornament.getWidth()), MOUTH * static_cast<float>(ornament.getWidth())).toNearestInt(), juce::Justification::centred, 1, 0.6f);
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
