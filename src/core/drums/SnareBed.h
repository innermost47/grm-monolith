// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/bodies/ResonatorBank.h"
#include "core/drums/SnareWires.h"
#include "models/bodies/BodyModuleParams.hpp"
#include "models/drums/SnareParams.hpp"

namespace instrument
{
	// A snare unit under the body a module plays, as under the batter head of a snare drum: the snare-side head,
	// its strands, and the shell's air between the two heads. The body pushes the air with the volume it sweeps,
	// the air pushes the snare-side head, the head throws the strands off and they rattle on it. The unit has its
	// own head and settings, so its rattle depends on how much air the body moves, never on how the body is tuned or
	// listened to, and it never acts back on the body (the body is far heavier than the air's push on it).
	class SnareBed
	{
	public:
		SnareBed();

		// Follows the unit's settings; the head is set up again only when its tension or the sample rate changes,
		// keeping its motion. A strainer at 0 switches the unit off, fading it out.
		void configure(const SnareParams &settings, double sampleRate);
		// A still head, strands at rest on it.
		void reset();

		bool isActive() const { return presence > 0.0 || targetPresence > 0.0; }

		// One sample: bodyVolume is the volume the body has swept after its own step (m^3). Returns the unit's
		// output, in the body's output units.
		double tick(double bodyVolume, double dt);

	private:
		static BodyModuleParams headParams(double tension);

		ResonatorBank head;
		SnareWires wires;
		double headTension = 0.0; // N/m the head is set up with, 0 before the first setup
		double sampleRate = 0.0;
		double airStiffness = 0.0; // N/m
		double level = 0.0;
		double presence = 0.0, targetPresence = 0.0; // 0..1, the unit's fade
		double presenceStep = 0.0;					  // per sample
	};
}
