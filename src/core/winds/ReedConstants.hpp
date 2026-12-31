// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <iterator>
#include "core/engine/CoreConstants.hpp"
#include "models/winds/ReedId.hpp"
#include "models/winds/ReedSpec.hpp"

namespace instrument::reeds
{
	constexpr const char *NAMES[ReedCount] = {"Plain reed", "Clarinet", "Bass clarinet", "Duduk", "Crumhorn", "Tenor saxophone", "Oboe", "Bassoon", "Shehnai"};

	constexpr double FORCE = 6.0; // the breath knob a reed starts from
	// Of the pressure that shuts the reed: just over the least that makes it speak, up to where it beats against the lay.
	constexpr double SOFTEST = 0.42, LOUDEST = 0.85;
	constexpr double SPEAKS = 0.36; // about the least: a third of it for a pipe without losses, a little more for a real one (estimate). A breath that hesitates stays over it.
	constexpr double USUAL = 0.72; // where the pipe is cut to play in tune
	// A louder player opens the lips: the reed swings wider, and all of its sound with it (estimate).
	constexpr double LEVEL = 5.0; // as REED_LEVEL_CALIBRATION
	constexpr double SOFT_SWING = 0.35;
	// From lips barely laid on the reed to the hardest bite: how much less it lets through, and how much stiffer it gets (estimates).
	constexpr double BITE_OCTAVES = 1.0, BITE_STIFFENS = 0.4;
	constexpr double WHEEL_BITE = 0.5; // of that way, for the pitch wheel at one of its ends
	constexpr double VIBRATO_BITE = 1.0; // of that way, for a vibrato of the whole pressure: the jaw makes it, not the breath (estimate)
	// No reed plays higher than itself: a player who climbs there pinches it, just enough (Maugeais & Dalmont, Acta Acustica 8, 60, 2024).
	constexpr double PINCHED = 1.2, PINCH_BEND = 8.0;
	constexpr double WIDEST_TAPER = 0.35; // a pipe shortened past that plays its next register: the reed never sits further up its cone (estimate)
	// With the breath, the room the lips leave the reed is what a player shapes a tone with (Guillemain, Kergomard & Voinier, JASA 118, 2005; Barthet et al.,
	// Acta Acustica 96, 2010): wide open, its flow is a sharper pulse and the harmonics stand out. Octaves of it, for the wheel all the way up (estimate).
	constexpr double WHEEL_FREES = 1.7;
	constexpr double GLIDE = 0.012;		  // s, for its knobs under a held note
	constexpr double AIR_HZ = 5000.0;	  // of the turbulence in the slit (estimate)

	// Measured: the duduk whole (Maugeais & Dalmont, above: 6 mm of radius, 480 Hz, Q of 3.3, and zeta from its slit), the resonance of a
	// clarinet's reed there too (2000 Hz), its zeta of 0.4 (Silva, Kergomard, Vergez & Gilbert, JASA 124, 2008), its bore of
	// 14.6 mm, that of a bass clarinet, 23.4 mm (Selmer). Cones: half-angles of 1.52 degrees for the tenor saxophone, 0.71 for the oboe,
	// 0.41 for the bassoon (Wolfe, UNSW, "Bore angle of woodwinds"); the oboe's zeta from a slit of 2 mm2 shut by 33 kPa (Almeida, Vergez &
	// Causse, JASA 121, 2007). Every other number is an estimate: the Q of the canes, whose lips damp them down to 1 or 1.5 (more, and they
	// whistle on the high resonances of the pipe), the throats, 0.26 of the bell (less, and the lowest notes jump to their octave), the cutoffs.
	constexpr ReedSpec SPECS[ReedCount] = {
		{"Plain reed"},
		{"Clarinet", GEOM_CLOSED_TUBE, 50, 0.0073, 0.0, {2000.0, 1.2, 0.40, 0.06, 0.018, 1500.0}},
		{"Bass clarinet", GEOM_CLOSED_TUBE, 34, 0.0117, 0.0, {1300.0, 1.0, 0.45, 0.08, 0.030, 900.0}},
		{"Duduk", GEOM_CLOSED_TUBE, 53, 0.0060, 0.0, {480.0, 3.3, 0.375, 0.20, 0.045, 1200.0}},
		{"Crumhorn", GEOM_CLOSED_TUBE, 48, 0.0040, 0.0, {1700.0, 1.5, 0.70, 0.03, 0.012, 1800.0}},
		{"Tenor saxophone", GEOM_CONE, 44, 0.0438, 0.0116, {1500.0, 1.2, 0.55, 0.12, 0.020, 900.0}},
		{"Oboe", GEOM_CONE, 58, 0.0091, 0.0024, {2600.0, 1.4, 0.42, 0.04, 0.015, 1500.0}},
		{"Bassoon", GEOM_CONE, 34, 0.0210, 0.0056, {1100.0, 1.4, 0.80, 0.06, 0.022, 500.0}},
		{"Shehnai", GEOM_CONE, 60, 0.0130, 0.0037, {2200.0, 1.5, 0.65, 0.10, 0.012, 1600.0}},
	};
	static_assert(std::size(SPECS) == ReedCount);
}
