// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/midi/HandControls.hpp"

namespace instrument
{
	// The key gives a note its attack, then the hand has the breath: what the modulation wheel and a breath controller make of it, on
	// anything that is blown.
	class BreathHand
	{
	public:
		// What is left of the stroke: all of it while the wheel stands where the key found it or goes up, less and less as it comes down.
		static double kept(const HandControls &hand);
		// The strength of the note, over that of its key: down to a calm breath once nothing is left of the stroke.
		static double calmed(const HandControls &hand, double velocity);
		// How far the hand pushes the breath, from what the note asks for to the hardest one, 0 to 1. `struck`: what the key asked for already.
		static double pushed(const HandControls &hand, double struck);
		// The breath of the note that a breath controller lets through, 0 to 1. Its half is the breath the note asks for.
		static double let(const HandControls &hand);
		static bool byWheel(const BodyModuleParams &params); // the modulation wheel pushes the breath there
		// The breath in the hand comes nearer to `asked` by `share` of the way, without a jump when a controller or a roll starts or stops.
		static double follow(double blown, double asked, double share);
	};
}
