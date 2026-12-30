// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/InputPetal.h"
#include <cmath>
#include <utility>
#include "models/window/ui.hpp"

using instrument::light::PetalCurve;

namespace
{
	constexpr float LEAP = 0.06f;		// of its place: a stroke, not the end of the last one
	constexpr double APART = 0.09;		// s, between two strokes
	constexpr float SHADE_STEP = 0.02f; // of the tint
	constexpr float LEADS = 0.62f;		// how solid the matter of who leads is

	bool same(const instrument::FeelInput &a, const instrument::FeelInput &b) { return a.gain == b.gain && a.threshold == b.threshold && a.curve == b.curve && a.tone == b.tone; }
}

InputPetal::InputPetal(UiContext &context, int strip) : FeelPetal(context, juce::Colour(ui::palette().gold)), ear(context, strip) {}

FeelAnswer InputPetal::answer()
{
	const auto law = ear.law();
	if (const float tint = ear.tint(); !drawn || !same(*drawn, law) || std::abs(tint - shade) > SHADE_STEP)
	{
		shade = tint;
		drawn = law;
		heard = PetalCurve::heard(law, tint);
	}
	return {heard, PetalCurve::placeOf(ear.level()), ear.connected() ? 1.0f : 0.0f, 0.0f, LEADS, ear.connected()};
}

bool InputPetal::strikes(double elapsed)
{
	const float now = PetalCurve::placeOf(ear.level()), was = std::exchange(before, now);
	since += elapsed;
	if (now - was < LEAP || since < APART || ear.effort() <= 0.0f)
		return false;
	since = 0.0;
	return true;
}
