// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/drums/HandContact.hpp"
#include "models/drums/HandPart.hpp"

// The flesh and mass of a finger: Jindrich, Zhou, Becker & Dennerlein, "Non-linear viscoelastic models predict fingertip
// pulp force-displacement characteristics during voluntary tapping", J. Biomechanics 36 (2003), eqs. 1-3, tables 1-2,
// relaxed high-speed taps. T(x) = b/m (exp(m x) - 1), of which a share c1 relaxes at the rate v.
namespace instrument::hand
{
	constexpr double GROWTH = 2.46;		// m, 1/mm
	constexpr double SCALE = 0.24;		// b, N/mm
	constexpr double RELAXING = 0.18;	// c1
	constexpr double RELAX_RATE = 413.0; // v, 1/s
	// Their mean initial energy (4.1 N mm) at their mean initial speed (0.91 m/s).
	constexpr double FINGER_MASS = 2.0 * 0.0041 / (0.91 * 0.91);
	// A loose finger folds as it lands: only its last phalanx is behind the blow (estimate).
	constexpr double TIP_MASS = 0.4 * FINGER_MASS;
	// Of a whole hand: ISO/TS 15066, body model of the hand and fingers. The wrist gives way: a fifth of it is
	// behind the palm (estimate), which leaves the head before the drum's air has swung half its first period.
	constexpr double HAND_MASS = 0.6;

	// Contact sizes and pads, counted from a hand's proportions: estimates.
	constexpr HandContact PARTS[HandPartCount] = {
		{},
		{FINGER_MASS, 1.0, 0.007},
		{TIP_MASS, 1.0, 0.007},
		{4.0 * TIP_MASS, 4.0, 0.014},
		{2.0 * FINGER_MASS, 8.0, 0.02},
		{4.0 * FINGER_MASS, 12.0, 0.03},
		{0.2 * HAND_MASS, 40.0, 0.055},
	};

	// A hand that stays on the head holds it down under itself, and the head around it goes on alone, shorter and tighter.
	// For each pad of flesh, in N.s/m (estimate): a whole flat hand is then 160, inside the 50-250 N.s/m of the driving
	// point impedance of a hand (ISO 10068 gives its range).
	constexpr double RESTING = 4.0;
	constexpr double FIRM_PALM = 150.0;	 // 1/s: DrumStroke::palm of a hand that rests with all of it
	constexpr double SETTLING = 0.003;	 // s, the time it takes to lie there (estimate)
	constexpr double SPEED = 5.0;		// m/s, a full blow at the drum's own force (estimate)
	constexpr double LIFT = 400.0;		// m/s^2, the player takes the hand back: a hand that lingers chokes the head (estimate)
	constexpr double FIRMNESS_OCTAVES = 4.0; // of the flesh's stiffening, over the Hardness knob (estimate)
	// A hand does not land as one smooth body: the unevenness of its skin, the same all over it, how fast it varies and
	// how soon it is over (estimates):
	// skin and fingers have all landed by then, and a grain that lasted as long as the contact would rasp.
	constexpr double GRAIN = 0.06, GRAIN_HZ = 2200.0, GRAIN_SECONDS = 0.003;
}
