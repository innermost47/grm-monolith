// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModuleDisc.h"
#include <cmath>
#include "core/modules/ParameterRegistry.h"
#include "models/gestures/LfoParams.hpp"
#include "models/window/ui.hpp"
#include "style/BodySketch.h"
#include "style/DepthInk.h"

namespace
{
	constexpr float BODY = 1.15f;						 // of the radius, how wide the body is
	constexpr float ORBIT = 0.74f, NEXT = 0.075f;		 // of the radius, where the gestures turn
	constexpr float SMALLEST = 5.0f, LARGEST = 13.0f;	 // px, a gesture by its reach
	constexpr float TRAIL = 1.1f;						 // rad behind it
	constexpr int TRAIL_STEPS = 12;
}

ModuleDisc::ModuleDisc(UiContext &context, int m) : ui(context), module(m), motion(context, m)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "disc");
	ui.frames.add(this);
}

ModuleDisc::~ModuleDisc() { ui.frames.remove(this); }

int ModuleDisc::gestures() const
{
	int count = 0;
	for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
		count += ui.gestures.settings(module, s).aims() ? 1 : 0;
	return count;
}

void ModuleDisc::frame(double elapsed)
{
	if (!isShowing())
		return;
	const bool turned = turning > 0;
	turning = gestures();
	if (motion.advance(elapsed) || turned || turning > 0)
		repaint();
}

void ModuleDisc::paint(juce::Graphics &g)
{
	const auto area = getLocalBounds().toFloat();
	const auto centre = area.getCentre();
	const float radius = 0.5f * juce::jmin(area.getWidth(), area.getHeight());
	motion.paintDisc(g, centre, radius);
	BodySketch(motion.pose(), juce::Rectangle<float>(BODY * radius, BODY * radius).withCentre(centre)).paint(g);
	int orbit = 0;
	for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
	{
		const auto gesture = ui.gestures.settings(module, s);
		if (!gesture.aims())
			continue;
		const float r = radius * (ORBIT + NEXT * static_cast<float>(orbit++));
		const auto angle = static_cast<float>(ui.gestures.phase(module, s)) * juce::MathConstants<float>::twoPi;
		const float size = SMALLEST + (LARGEST - SMALLEST) * juce::jlimit(0.0f, 1.0f, std::abs(static_cast<float>(gesture.depth)));
		const auto ink = ui::moduleInk(module).withAlpha(ui::depthInk(gesture.depth));
		for (int i = 0; i < TRAIL_STEPS; ++i)
		{
			const float from = angle - TRAIL * static_cast<float>(i + 1) / TRAIL_STEPS, to = angle - TRAIL * static_cast<float>(i) / TRAIL_STEPS, near = 1.0f - static_cast<float>(i) / TRAIL_STEPS;
			juce::Path trail;
			trail.addCentredArc(centre.x, centre.y, r, r, 0.0f, from, to, true);
			g.setColour(ink.withMultipliedAlpha(0.55f * near * near));
			g.strokePath(trail, juce::PathStrokeType(0.35f * size * near + 0.6f));
		}
		g.setColour(ink);
		g.fillEllipse(juce::Rectangle<float>(size, size).withCentre(centre.getPointOnCircumference(r, angle)));
	}
}

void ModuleDisc::mouseUp(const juce::MouseEvent &e)
{
	if (onClick && !e.mods.isPopupMenu() && e.mouseWasClicked())
		onClick();
}
