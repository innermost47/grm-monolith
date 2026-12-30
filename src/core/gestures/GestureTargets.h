// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/gestures/GestureFrame.hpp"

namespace instrument
{
	// Turns a gesture's travel into the module's own units, with the same law as its knob.
	class GestureTargets
	{
	public:
		// Moves the knobs of the frame. Returns whether the body has to be set up again.
		static bool apply(const GestureFrame &frame, BodyModuleParams &params);
		// Brings a knob to `share` (0 to 1) of its travel; one with a centre, to that share of its distance from it.
		static void scale(int target, float share, BodyModuleParams &params);
		static bool isSwitch(int target) { return target == LfoToot || target == LfoNose || target == LfoShut; }
		static bool isKnob(int target); // turned by a hand: neither a switch nor an organ of the mouth
		static bool shapesBody(int target);
		// The travel of a knob as `params` have it, and back.
		static float read(int target, const BodyModuleParams &params);
		static void write(int target, float travel, BodyModuleParams &params);
		// A knob's value in its own units for a travel of 0 to 1, and back.
		static float value(int target, float travel);
		static float travel(int target, float value);
	};
}
