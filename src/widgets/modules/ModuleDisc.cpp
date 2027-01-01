// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModuleDisc.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include "core/modules/ParameterRegistry.h"
#include "models/gestures/LfoParams.hpp"
#include "models/window/ui.hpp"
#include "style/BodySketch.h"
#include "style/DepthInk.h"

namespace
{
	constexpr float BODY = 1.15f;						 // of the radius, how wide the body is
	constexpr float ORBIT = 0.74f, NEXT = 0.075f;		 // of the radius, where the gestures turn
	constexpr float INMOST = 0.62f;						 // and as near to the body as many of them come
	constexpr float EDGE = 1.3f;						 // px, the dark line around each, and what stays free at the rim
	constexpr float ROOMY = 10.0f, FINEST = 0.5f;		 // px between two orbits where they are at their full size; the least of it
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
	paintGestures(g, centre, radius);
}

// However many they are, each has an orbit of its own between the body and the rim. The more of them, the finer they are; what reaches
// the least passes before the others, and a dark line keeps two of them apart.
void ModuleDisc::paintGestures(juce::Graphics &g, juce::Point<float> centre, float radius) const
{
	struct Turning { float orbit, angle, reach; juce::Colour ink; };
	std::vector<Turning> all;
	for (int s = 0; s < instrument::LFOS_PER_MODULE; ++s)
		if (const auto gesture = ui.gestures.settings(module, s); gesture.aims())
			all.push_back({static_cast<float>(all.size()), static_cast<float>(ui.gestures.phase(module, s)) * juce::MathConstants<float>::twoPi,
				juce::jlimit(0.0f, 1.0f, std::abs(static_cast<float>(gesture.depth))), ui::moduleInk(module).withAlpha(ui::depthInk(gesture.depth))});
	if (all.empty())
		return;
	const float rim = radius - 0.5f * LARGEST - EDGE, between = static_cast<float>(all.size()) - 1.0f;
	const float step = juce::jmin(NEXT * radius, (rim - INMOST * radius) / juce::jmax(1.0f, between)), first = juce::jmin(ORBIT * radius, rim - step * between);
	const float fine = juce::jmap(juce::jlimit(0.0f, 1.0f, step / ROOMY), FINEST, 1.0f);
	const auto sizeOf = [fine](const Turning &one) { return fine * (SMALLEST + (LARGEST - SMALLEST) * one.reach); };
	std::stable_sort(all.begin(), all.end(), [](const Turning &a, const Turning &b) { return a.reach > b.reach; });
	for (const auto &one : all)
	{
		const float r = first + step * one.orbit, wide = juce::jmin(0.35f * sizeOf(one), 0.5f * step);
		for (int i = 0; i < TRAIL_STEPS; ++i)
		{
			const float from = one.angle - TRAIL * static_cast<float>(i + 1) / TRAIL_STEPS, to = one.angle - TRAIL * static_cast<float>(i) / TRAIL_STEPS, near = 1.0f - static_cast<float>(i) / TRAIL_STEPS;
			juce::Path trail;
			trail.addCentredArc(centre.x, centre.y, r, r, 0.0f, from, to, true);
			g.setColour(one.ink.withMultipliedAlpha(0.55f * near * near));
			g.strokePath(trail, juce::PathStrokeType(wide * near + 0.6f));
		}
	}
	for (const auto &one : all)
	{
		const auto at = centre.getPointOnCircumference(first + step * one.orbit, one.angle);
		const auto dot = juce::Rectangle<float>(sizeOf(one), sizeOf(one)).withCentre(at);
		g.setColour(juce::Colour(ui::palette().charcoalDark).withAlpha(one.ink.getFloatAlpha()));
		g.fillEllipse(dot.expanded(EDGE));
		g.setColour(one.ink);
		g.fillEllipse(dot);
	}
}

void ModuleDisc::mouseUp(const juce::MouseEvent &e)
{
	if (onClick && !e.mods.isPopupMenu() && e.mouseWasClicked())
		onClick();
}
