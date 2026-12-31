// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <iterator>
#include "core/engine/CoreConstants.hpp"
#include "models/winds/FluteId.hpp"
#include "models/winds/FluteSpec.hpp"

namespace instrument::flutes
{
	constexpr const char *PARAMETER = "flute";
	constexpr const char *NAMES[FluteCount] = {"Organ pipe", "Concert flute", "Alto recorder", "Native American flute", "Bansuri",
											   "Quena", "Shakuhachi", "Ney", "Xiao", "Pan flute", "Dizi"};

	// The jet crosses its length at 0.4 of its speed (de la Cuadra; Terrien et al., arXiv:1402.3143, eq. 5).
	constexpr double CONVECTION = 0.4;
	// Its turbulence peaks at a fixed Strouhal number of its height (an estimate, the usual value for a free jet).
	constexpr double TURBULENCE_STROUHAL = 0.2;
	constexpr double CENTRING_SECONDS = 0.02;	 // estimate
	constexpr double PUFF = 1.0;				 // all of the jet goes into the pipe until it finds the edge, which then cuts it in two
	constexpr double LOOSE_AIR = 3.0;			 // the turbulence of a jet that has not found it, on top of its own (estimate)
	constexpr double EAGER = 1.5;				 // more sway for a jet that nothing holds yet: a small wave grows along it before it saturates (estimate)
	constexpr double CLIMBS = 8.0;				 // and for one that climbs to a register, whose lips have come forward (estimate: a few tens of ms, as a slur takes)
	constexpr double FINDING_PERIODS = 2.0;		 // of the note, swinging fully (estimate)
	constexpr double SLOWEST = 0.1;				 // of its speed, where a jet that starts is first felt
	constexpr double CHIFF_SECONDS = 0.03;		 // estimate
	constexpr double TURBULENCE_SWING = 0.5;	 // share of the turbulence that follows the jet in and out (estimate)
	// A strong breath drives the jet further past saturation than a soft one: louder is brighter (estimate).
	constexpr double EDGE_SOFT = 0.6, EDGE_LOUD = 1.5;
	constexpr double BREATH_RANGE = 8.0;		 // the breath knob multiplies or divides the turbulence by up to this
	constexpr double PIPE_EXPONENT = -0.43;		 // the bore of a panpipe against its note (Fletcher, below)
	constexpr double WIDEST_BORE = 0.1;			 // radius over the wavelength, above three octaves for all of them
	// The film of the dizi: mass, resistance and resonance fitted on a real one (Luan et al., arXiv:2409.04853v2,
	// section III.4), over a hole of 7.8 mm.
	constexpr double MEMBRANE_MASS = 8.0e-7;		// kg
	constexpr double MEMBRANE_RESISTANCE = 3.5e-3; // kg/s
	constexpr double MEMBRANE_HZ = 4000.0;
	constexpr double MEMBRANE_RADIUS = 0.0039;		// m
	// How it stiffens, in N/m^3: 8 E h S / (3 (1 - 0.3) a^4), a clamped round film stretched by its own deflection.
	// E h, 50 kN/m (10 GPa along the fibres, over 5 um), is an estimate, and the wrinkles are left out.
	constexpr double MEMBRANE_STRETCH = 8.0 * 5.0e4 * PI / (3.0 * 0.7 * MEMBRANE_RADIUS * MEMBRANE_RADIUS);
	// The air of a loud note: its pressure in a real flute (an estimate, 157 dB), and in the bank its speed over the
	// one the jet asks for (measured on the dizi).
	constexpr double LOUD_PRESSURE = 2000.0; // Pa
	constexpr double LOUD_SWING = 6.0;
	constexpr double NEUTRAL_BREATH = 0.5;
	// From the breath a note asks for to the hardest one: the jet goes that much faster on top. Harmonic n speaks around n times the speed.
	constexpr double HARDEST_BREATH = 2.0;
	// From the usual opening of the lips to the widest, or to the smallest: octaves of air (estimate).
	constexpr double LIP_OCTAVES = 1.5;
	constexpr double LEAPS_FROM[] = {0.65, 0.85}, LEAPS_TO[] = {0.75, 1.0}; // shares of that way where a struck leap starts and ends, to the octave of an open pipe and the twelfth of a closed one (measured)
	// Of a written breath, where a pipe leaves for its next register, and where it comes back from there, open at both ends or stopped:
	// the same for every flute, key and velocity, within an eighth (measured, BreathStages).
	constexpr double CLIMBS_AT[] = {0.72, 0.75}, FALLS_AT[] = {0.62, 0.70};
	constexpr double BREATH_GLIDE = 0.004; // s, over the steps of the controls
	constexpr double FAINTEST = 1e-4;	   // of what a note is blown with
	// A player without holes aims at one harmonic among its neighbours: lips forward, a thinner and faster jet. How narrow a band of the pipe
	// moves it, for each harmonic (estimate: enough to tell one from the next, not so much that a pushed breath cannot leave it).
	constexpr double AIMS = 0.7;
	constexpr double KNOB_GLIDE = 0.012;   // s, for a knob of the jet under a held note
	constexpr double ARRIVED = 1e-5;	   // of the knob's travel
	constexpr double FILM_GLIDE = 0.03, FILM_FADE = 0.02; // s, for a film to slide along its pipe, twice over, and to be glued or taken off
	constexpr double FILM_ARRIVED = 1e-6;				  // m
	constexpr double VIBRATO_COMES = 0.5;  // s, for a vibrato to reach its depth (estimate)
	// A key of a flute goes down in some 10 ms (Almeida, Chow, Smith & Wolfe, JASA 126, 2009): the least Finger Slide.
	constexpr double HOLE_SEMITONES = 2.0; // from one hole to the next, about an octave for six or seven of them
	// The air of an open hole against that of the pipe down to the next one: 1.25 for holes of 12 mm on a bansuri of 20 mm, whose wall is
	// 3 mm thick (estimate). Half open, a hole has done two thirds of its work.
	constexpr double HOLE_PULL = 1.25;
	constexpr double LIPS_FOLLOW = 0.015; // s, for the lips to bring the jet to a note the fingers have already made (estimate)
	constexpr double LEAPT = 0.3; // of the time the jet takes, from one step of the controls to the next: more than any finger does
	constexpr double OLDER_SLIDE = 0.07; // s, about as long as a flute slid before it had fingers
	constexpr double FORCE = 12.0; // the breath knob a flute starts from

	// Measured or published: the concert flute's 19 mm bore (Fletcher & Rossing), a survey of G4 Native American
	// flutes, 21.8 mm (Flutopedia), quenas of 16 to 20 mm in G, the shakuhachi's 545 mm for D4 with 21 mm at the top
	// and 17 mm at the foot, neys of 600 mm in D, panpipe diameters of 1.32 L^0.43 mm (Fletcher, JASA 117, 2005) and
	// the recorder's 4 mm window under a 1 mm windway (Verge et al.). Everything else about the jets, and the bores
	// of the recorder, bansuri, ney and xiao, are estimates.
	// The dizi is an F bangdi whose bore, 7.2 mm narrowing to 5.9, and holes were measured (Luan et al.,
	// arXiv:2409.04853v2, table 1); its jet is an estimate.
	constexpr FluteSpec SPECS[FluteCount] = {
		{"Organ pipe"},
		{"Concert flute", GEOM_OPEN_TUBE, 60, 0.0095, {0.008, 0.0010, 0.30, 1.10, 0.30, 0.8, 0.045}},
		{"Alto recorder", GEOM_OPEN_TUBE, 65, 0.0085, {0.004, 0.0010, 0.12, 0.75, 0.08, 1.5, 0.020}},
		{"Native American flute", GEOM_OPEN_TUBE, 67, 0.0109, {0.005, 0.0012, 0.15, 0.65, 0.35, 1.5, 0.035}},
		{"Bansuri", GEOM_OPEN_TUBE, 64, 0.0100, {0.009, 0.0012, 0.35, 0.90, 0.70, 0.8, 0.060}},
		{"Quena", GEOM_OPEN_TUBE, 67, 0.0090, {0.007, 0.0010, 0.45, 1.25, 0.90, 1.5, 0.030}},
		{"Shakuhachi", GEOM_OPEN_TUBE, 62, 0.0095, {0.009, 0.0012, 0.50, 1.30, 1.40, 2.0, 0.050}},
		{"Ney", GEOM_OPEN_TUBE, 62, 0.0080, {0.011, 0.0015, 0.60, 1.20, 2.20, 1.2, 0.070}},
		{"Xiao", GEOM_OPEN_TUBE, 62, 0.0085, {0.008, 0.0012, 0.30, 0.80, 0.60, 1.0, 0.070}},
		{"Pan flute", GEOM_CLOSED_TUBE, 67, 0.0065, {0.010, 0.0010, 0.40, 1.10, 1.10, 2.5, 0.025, 0.0, true}},
		{"Dizi", GEOM_OPEN_TUBE, 72, 0.0065, {0.006, 0.0010, 0.35, 1.20, 0.50, 1.2, 0.035, 0.0744}},
	};
	static_assert(std::size(SPECS) == FluteCount);
}
