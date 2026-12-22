// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <iterator>
#include "models/FluteId.hpp"
#include "models/FluteSpec.hpp"

namespace instrument::flutes
{
	constexpr const char *PARAMETER = "flute";
	constexpr const char *NAMES[FluteCount] = {"Organ pipe", "Concert flute", "Alto recorder", "Native American flute", "Bansuri",
											   "Quena", "Shakuhachi", "Ney", "Xiao", "Pan flute"};

	// The jet crosses its length at 0.4 of its speed (de la Cuadra; Terrien et al., arXiv:1402.3143, eq. 5).
	constexpr double CONVECTION = 0.4;
	// Its turbulence peaks at a fixed Strouhal number of its height (an estimate, the usual value for a free jet).
	constexpr double TURBULENCE_STROUHAL = 0.2;
	constexpr double CENTRING_SECONDS = 0.02;	 // estimate
	constexpr double PUFF = 4.0;				 // the first puff over the jet's steady drive (estimate)
	constexpr double CHIFF_SECONDS = 0.03;		 // estimate
	constexpr double TURBULENCE_SWING = 0.5;	 // share of the turbulence that follows the jet in and out (estimate)
	// A strong breath drives the jet further past saturation than a soft one: louder is brighter (estimate).
	constexpr double EDGE_SOFT = 0.6, EDGE_LOUD = 1.5;
	constexpr double BREATH_RANGE = 8.0;		 // the breath knob multiplies or divides the turbulence by up to this
	constexpr double WIDEST_BORE = 0.1;			 // radius over the wavelength, above three octaves for all of them
	constexpr double NEUTRAL_BREATH = 0.5;
	constexpr double FORCE = 12.0; // the breath knob a flute starts from

	// Measured or published: the concert flute's 19 mm bore (Fletcher & Rossing), a survey of G4 Native American
	// flutes, 21.8 mm (Flutopedia), quenas of 16 to 20 mm in G, the shakuhachi's 545 mm for D4 with 21 mm at the top
	// and 17 mm at the foot, neys of 600 mm in D, panpipe diameters of 1.32 L^0.43 mm (Fletcher, JASA 117, 2005) and
	// the recorder's 4 mm window under a 1 mm windway (Verge et al.). Everything else about the jets, and the bores
	// of the recorder, bansuri, ney and xiao, are estimates.
	constexpr FluteSpec SPECS[FluteCount] = {
		{"Organ pipe"},
		{"Concert flute", GEOM_OPEN_TUBE, 60, 0.0095, 0.0, 0.008, 0.0010, 0.30, 1.10, 0.30, 0.8, 0.045},
		{"Alto recorder", GEOM_OPEN_TUBE, 65, 0.0085, 0.0, 0.004, 0.0010, 0.12, 0.75, 0.08, 1.5, 0.020},
		{"Native American flute", GEOM_OPEN_TUBE, 67, 0.0109, 0.0, 0.005, 0.0012, 0.15, 0.65, 0.35, 1.5, 0.035},
		{"Bansuri", GEOM_OPEN_TUBE, 64, 0.0100, 0.0, 0.009, 0.0012, 0.35, 0.90, 0.70, 0.8, 0.060},
		{"Quena", GEOM_OPEN_TUBE, 67, 0.0090, 0.0, 0.007, 0.0010, 0.45, 1.25, 0.90, 1.5, 0.030},
		{"Shakuhachi", GEOM_OPEN_TUBE, 62, 0.0095, 0.0, 0.009, 0.0012, 0.50, 1.30, 1.40, 2.0, 0.050},
		{"Ney", GEOM_OPEN_TUBE, 62, 0.0080, 0.0, 0.011, 0.0015, 0.60, 1.20, 2.20, 1.2, 0.070},
		{"Xiao", GEOM_OPEN_TUBE, 62, 0.0085, 0.0, 0.008, 0.0012, 0.30, 0.80, 0.60, 1.0, 0.070},
		{"Pan flute", GEOM_CLOSED_TUBE, 67, 0.0065, -0.43, 0.010, 0.0010, 0.40, 1.10, 1.10, 2.5, 0.025},
	};
	static_assert(std::size(SPECS) == FluteCount);
}
