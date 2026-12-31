// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/winds/BreathKnobs.hpp"
#include "models/winds/ReedDesign.hpp"

// The knobs of a reed beside its pipe. The list, a saved sound and the engine all read them here.
namespace instrument::reeds
{
	constexpr flutes::Knob<ReedDesign> REED[] = {
		{"reed_hz", "Reed Resonance", "Hz", &ReedDesign::resonance, 1.0, 200.0f, 6000.0f, true},
		{"reed_ring", "Reed Ring", "", &ReedDesign::ring, 1.0, 0.5f, 10.0f, true},
		{"reed_opening", "Reed Opening", "", &ReedDesign::opening, 1.0, 0.1f, 1.0f, true},
		{"reed_air", "Reed Air", "", &ReedDesign::air, 1.0, 0.0f, 1.0f, false},
		{"reed_attack", "Reed Attack", "ms", &ReedDesign::attack, 1e3, 5.0f, 300.0f, true},
		{"reed_holes", "Holes Cutoff", "Hz", &ReedDesign::cutoff, 1.0, 200.0f, 8000.0f, true},
	};
	enum Wheel { Vibrato = 0, Breath = 1, Brightness = 2 };
	constexpr const char *WHEEL_ID = "reed_wheel", *WHEELS[] = {"Pitch vibrato", "Breath", "Brightness"};
	constexpr const char *PREFIX = "reed_", *PARAMETER = "reed";
}
