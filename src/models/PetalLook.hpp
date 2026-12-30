// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <JuceHeader.h>
#include "../light/PetalCurve.h"
#include "../light/PetalFigure.h"

// What a petal of the mandala shows now.
struct PetalLook
{
	static constexpr int RINGS = 3;
	instrument::light::PetalCurve outline;
	const instrument::light::PetalFigure *figure = nullptr;
	float now = 0.0f, stored = 0.0f;				 // how high it is filled; the share of that whose hearts are warm
	float body = 1.0f;								 // how solid that matter is: who leads is a line, who follows is matter
	float awake = 0.0f;								 // the outline: 0 asleep, 1 alive
	std::array<float, RINGS> rings{}, fades{};		 // how high it stood, and how visible that still is
	juce::Colour colour;
};
