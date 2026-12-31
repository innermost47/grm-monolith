// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// The jet of air of a flute and the mouth it crosses: all that tells one from another beside its pipe. Every one of them is a knob.
	struct JetDesign
	{
		double length = 0.008;	   // m, from the lips or the windway to the edge
		double height = 0.001;	   // m, of the opening the jet leaves
		double offset = 0.3;	   // of the edge from the jet's axis, over the jet's half-width: the even harmonics
		double edge = 1.1;		   // how hard the jet is driven past saturation: the bright harmonics
		double noise = 0.3;		   // turbulence over the jet's own drive
		double chiff = 0.8;		   // extra turbulence while the note starts
		double attack = 0.045;	   // s
		double membraneAt = 0.0;   // m, from the mouth to a hole closed by a film (PipeMembrane); 0 for none
		bool pipes = false;		   // one for each note, side by side, instead of holes along one
		bool natural = false;	   // a pipe without a hole: a key takes the harmonic of it that is nearest
	};
}
