// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/ModuleGeom.hpp"

namespace instrument
{
	// What tells one flute from another: its bore, and the jet of air that crosses its mouth.
	struct FluteSpec
	{
		const char *name = "";
		int geom = GEOM_OPEN_TUBE;
		int lowest = 60;			// MIDI note with every hole closed
		double bore = 0.0095;		// m, radius at the lowest note
		double boreExponent = 0.0;	// the bore against the note's frequency: 0 for one pipe with holes
		double jetLength = 0.008;	// m, from the lips or the windway to the edge
		double jetHeight = 0.001;	// m, of the opening the jet leaves
		double offset = 0.3;		// of the edge from the jet's axis, over the jet's half-width: the even harmonics
		double edge = 1.0;			// how hard the jet is driven past saturation: the bright harmonics
		double breath = 0.1;		// turbulence over the jet's own drive
		double chiff = 1.0;			// extra turbulence while the note starts
		double attack = 0.04;		// s
		double membraneAt = 0.0;	// m, from the mouth to a hole closed by a film (PipeMembrane); 0 for none
	};
}
