// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Pull: sideways along a parda. Press: down beside a movable bridge, which holds the speaking length.
	enum class MeendKind { Pull, Press };

	// How one stopped note bends when its wire is pulled sideways on the parda (SI units). A zero reach means
	// the note sounds on an open string, with no fret to pull it along.
	struct MeendLaw
	{
		double speaking = 0.0; // parda to bridge
		double behind = 0.0;   // nut to parda
		double stiffness = 0.0; // EA / T0 of the wire
		double reach = 0.0; // first limit reached among fret travel, lateral force and the MIDI fifth
		MeendKind kind = MeendKind::Pull;
	};
}
