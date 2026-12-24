// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One vibration mode before discretisation: frequency, modal amplitudes at the excitation and pickup
	// points, an extra decay rate (1/s) for losses the topology models itself (walls, formant bandwidth), and the
	// mode's mean over the body's surface (Topology::surfaceArea): times that area, the volume it sweeps per metre
	// of modal displacement (0 where the topology does not push air as a piston). In a pipe with a film over a hole
	// (FluteSpec::membraneAt), at_v is instead how much the mode squeezes the air under it, per metre.
	struct RawMode
	{
		double f = 0.0;
		double at_e = 0.0;
		double at_p = 0.0;
		double extraDecay = 0.0;
		double at_v = 0.0;
		int group = 0;	  // the bell of a set of jingles
		double solid = 1.0; // share of the body's own loss it feels: air moving with it feels less
		double at_s = 0.0;	// at a second way out, the soft palate of a mouth
		int kin = -1;		// which vibration of the body it is, whatever its pitch: its place in the list the topology writes, unless it says
		int half = 0;		// of a pair of modes that beat, 1 the lower and 2 the higher; 0 when it is whole
	};
}
