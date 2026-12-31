// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/ScalingLaw.hpp"
#include "models/midi/HandControls.hpp"
#include "models/winds/AirAsked.hpp"
#include "models/winds/ReedSpec.hpp"

namespace instrument
{
	// The reed instruments: one pipe with finger holes, a cylinder or a cone, and a reed that has a weight.
	class Reeds
	{
	public:
		static bool is(const BodyModuleParams &params) { return is(params.geom, params.exciter, params.reedKind); }
		static bool is(int geom, int exciter, int reed);
		// Length of the pipe with every hole closed (m).
		static double length(const ReedSpec &spec);
		// How narrow a cone is where the reed sits, over its wide end; a knob holds it (shape).
		static double taper(const ReedSpec &spec) { return spec.throat / spec.bore; }
		static ScalingLaw scaling(const BodyModuleParams &params, ScalingLaw law);
		// The reed stays where it is as the holes shorten a cone from the other end.
		static void seat(const BodyModuleParams &knobs, BodyModuleParams &note);
		// The knobs of the pipe itself, as the note finds it: where the reed sits on a cone that many times shorter.
		static double seated(const BodyModuleParams &knobs, double shorter);
		// The lips on it for a note: `bite` from -1 to 1, 0 as the knobs have it. They pinch it when the note asks for more than it has.
		static ReedDesign held(const BodyModuleParams &params, double hz, double bite = 0.0);
		static double bite(const BodyModuleParams &params, const HandControls &hand);
		// How far the hand frees the reed, 0 to 1, and how much more room that leaves it.
		static double freed(const BodyModuleParams &params, const HandControls &hand);
		static double room(double freed);
		// How far above the resonance of its pipe the note sounds (semitones): below it, for a reed is late and gives.
		static double pull(const BodyModuleParams &params, double hz);
		// How hard it is blown, 0 to 1: that effort, as the hand leaves it.
		static double effort(const BodyModuleParams &params, const HandControls &hand, double struck, double velocity);
		static AirAsked air(double effort); // what that asks of the player
	};
}
