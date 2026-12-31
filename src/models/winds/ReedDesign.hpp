// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A blade of cane, or two, that shuts the way of the breath: all that tells one from another beside its pipe. Every one of them is a knob.
	struct ReedDesign
	{
		double resonance = 2000.0; // Hz, of the blade under the lips: what goes faster than it is no longer followed
		double ring = 2.5;		   // its quality factor
		double opening = 0.4;	   // what it lets through, against what the pipe takes: zeta
		double air = 0.1;		   // turbulence of the breath in the slit
		double attack = 0.02;	   // s, for the breath to come once the tongue leaves
		double cutoff = 1500.0;	   // Hz, above which the sound leaves by the open holes instead of coming back to the reed
	};
}
