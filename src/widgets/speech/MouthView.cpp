// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/speech/MouthView.h"
#include "core/player/speech/SpokenSounds.h"
#include "models/bodies/ModuleGeom.hpp"
#include "models/window/ui.hpp"
#include "style/BodySketch.h"

namespace { constexpr float CORNER = 8.0f, INSET = 4.0f, SPEAKS = 0.5f; } // px; how strong the breath of a still mouth is drawn

MouthView::MouthView(UiContext &context, int m) : ui(context), module(m), motion(context, m, BodyMotion::Asleep::Shown)
{
	setName("Mouth");
	setInterceptsMouseClicks(false, false);
	shown = motion.pose();
	shown.geom = instrument::GEOM_VOCAL_TRACT;
}

void MouthView::advance(double elapsed, const std::optional<instrument::Syllable::Sound> &still)
{
	const bool moved = motion.advance(elapsed), other = std::exchange(held, still) != still;
	if (!moved && !other && !still)
		return;
	const auto before = shown.organs;
	shown = motion.pose();
	shown.geom = instrument::GEOM_VOCAL_TRACT;
	if (still)
	{
		const auto &o = shown.organs;
		const auto &order = stance.of(shown.singer, *still, {o[0], o[1], o[2], o[3], o[4], o[5], shown.ring});
		const auto &g = order.organs;
		shown.organs = {static_cast<float>(g.jaw), static_cast<float>(g.tongue), static_cast<float>(g.height), static_cast<float>(g.lips), static_cast<float>(g.larynx), static_cast<float>(g.velum)};
		shown.strokes = order.strokes;
		shown.inhales = false;
		shown.energy = still->which < 0 || instrument::SpokenSounds::at(still->which).voiced || instrument::SpokenSounds::at(still->which).vowel ? SPEAKS : 0.0f;
	}
	if (moved || other || before != shown.organs)
		repaint();
}

void MouthView::paint(juce::Graphics &g)
{
	const auto area = getLocalBounds().toFloat();
	juce::Path ground;
	ground.addRoundedRectangle(area, CORNER);
	motion.paintGround(g, ground);
	BodySketch(shown, area.reduced(INSET)).paint(g);
}
