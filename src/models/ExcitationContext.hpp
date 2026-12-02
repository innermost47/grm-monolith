// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What an exciter needs to know about the note it plays and the body it drives.
	struct ExcitationContext
	{
		double sampleRate = 48000.0;
		double frequency = 440.0;  // Hz, the note with the module's tuning applied
		double velocity = 1.0;	   // 0..1
		double force = 3.0;		   // module force knob
		double hardness = 0.5;	   // module hardness knob, 0..1
		double modalMass = 1.0;	   // kg, of the driven body
		double damping = 1.0;	   // 1/s, decay rate of the body's lowest mode

		// The velocity a strike of the same force gives this body (m/s): the level every exciter aims for.
		double targetVelocity() const;
		// Velocity damping resistance of the body's lowest mode, R = 2 sigma M (N.s/m).
		double resistance() const { return 2.0 * damping * modalMass; }
	};
}
