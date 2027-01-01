// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/voice/VocalAnatomy.hpp"
#include "models/winds/MouthGesture.hpp"

// The mouth of the man of VocalAnatomy.hpp as matter that moves: walls that stay, a jaw on its hinge, a tongue that keeps
// its volume, a lower lip that rides on the jaw. tools/voice/mouth_fit.py solves these numbers from his five measured
// airways; the resonances of the five vowels then come out within 5 % of the measured ones, the first two within 3 %.
// Widths are diameters in cm, places are sections from the glottis.
namespace instrument::anatomy
{
	constexpr double WALLS[AIRWAY_SECTIONS] = {
		0.75, 0.79, 0.81, 0.89, 1.06, 1.20, 1.08, 0.73, 0.37, 0.20, 0.20, 0.22, 0.26, 0.36, 0.53,
		0.72, 0.87, 1.00, 1.09, 1.14, 1.21, 1.36, 1.53, 1.66, 1.79, 1.95, 2.13, 2.27, 2.38, 2.51,
		2.62, 2.67, 2.64, 2.54, 2.41, 2.26, 2.07, 1.85, 1.61, 1.36, 1.19, 1.06, 0.93, 0.80};
	constexpr double AIRWAY_LENGTH = 17.2; // cm, the larynx at rest
	constexpr double LARYNX_TUBE = 6.0, LIP_PLACE = 41.0; // where the tongue begins, where the lips do
	constexpr double VELUM_PLACE = 22.0; // the edge of the soft palate; a sinking larynx stretches what lies under it
	constexpr double JAW_HINGE = 6.0;
	constexpr double TONGUE_BEHIND = 7.57, TONGUE_AHEAD = 13.42; // sections, on both sides of its top
	constexpr double TONGUE_ROOT = 3.0, TONGUE_TIP = 2.0;		 // over which it is held at both ends
	constexpr double GROOVE = 0.12, GROOVE_CORNER = 0.02;		 // cm, cm^2: what a tongue pressed on the palate leaves open

	// The travel of each organ: from the least to the most, a little further than the five vowels ask (estimates).
	struct Travel
	{
		double from, to;
		constexpr double at(double share) const { return from + share * (to - from); }
	};
	constexpr Travel JAW{-0.3, 2.7};		  // cm at the lips
	constexpr Travel TONGUE{14.0, 36.0};	  // sections, of its top
	constexpr Travel TONGUE_HEIGHT{0.0, 4.0}; // cm
	constexpr Travel LIPS{-0.3, 2.1};		  // cm, the jaw shut
	constexpr Travel LARYNX{2.5, -2.0};		  // cm sunk; the lips' own forward push is counted there, unless they are asked for it
	// Lips that round come forward, by about 3 mm from the i to the u of eight people, while their larynx goes down by as much (Hoole & Kroos, "Control of
	// larynx height in vowel production", ICSLP 1998, and its poster): the ring of muscle that purses them is the one that pushes them out.
	constexpr double LIPS_PUSHED = 0.35, LIPS_ROUND = 0.46, LIPS_PURSED = 0.2; // cm, as far as they go; below what opening they begin, and arrive (estimates)

	// Where he puts his organs on each vowel.
	constexpr MouthGesture VOWEL_GESTURES[VOWELS] = {
		{},
		{0.058, 0.705, 0.467, 0.732, 0.535, 0.0},
		{0.212, 0.812, 0.930, 0.394, 0.623, 0.0},
		{0.230, 0.228, 0.417, 0.453, 0.516, 0.0},
		{0.210, 0.531, 0.865, 0.177, 0.027, 0.0}};
	// The widest a singer opens on a high note, for the first resonance to follow it: about 900 Hz for him.
	constexpr MouthGesture WIDE_OPEN{0.75, 0.212, 0.35, 0.95, 1.0, 0.0};

	// A singer who carries over an orchestra narrows the tube above the folds until it is six times narrower than the throat:
	// Sundberg, "Articulatory interpretation of the singing formant", JASA 55, 1974. How softly it widens again is an estimate.
	constexpr double NARROWEST_TUBE = 1.0 / 6.0, TUBE_EDGE = 0.004; // of its section at rest, m

	// The nose, from the soft palate to the nostrils: means of four people by magnetic resonance, both passages together.
	// Dang, Honda & Suzuki, "Morphological and acoustical analysis of the nasal and the paranasal cavities", ATR report
	// TR-H-0030, 1993, table I. The surface is many times that of a round pipe, hence its losses. The sinuses are left out.
	struct NasalPart { double length, volume, surface; }; // cm, cm^3, cm^2
	constexpr NasalPart NOSE[] = {{3.9, 7.8, 22.6}, {4.4, 10.7, 88.7}, {3.4, 4.6, 29.2}};
	constexpr int NASAL_MODES = 8;
	constexpr int NASAL_SHAPES = 6; // from open wings to wings sucked in halfway, solved beforehand
	// The way through the soft palate, wide open: estimates.
	constexpr double VELAR_OPENING = 1e-4, VELAR_LENGTH = 0.01; // m^2, m
	// The piriform fossae, beside the larynx: means of both sides, over three vowels, of three men, then of a woman. Dang & Honda, "Acoustic
	// characteristics of the piriform fossa in models and humans", ATR report TR-H-0189, 1996 (JASA 101, 1997), table I and figure 2. They hardly
	// move in speech. A child's follow the size of their throat (estimate).
	struct Pocket { double depth, volume; }; // cm, cm^3, of each
	constexpr Pocket MAN_POCKET{1.83, 1.33}, WOMAN_POCKET{1.73, 1.03};
	constexpr double POCKET_PLACE = 0.020;						// m over the folds of the man, where they open
	constexpr double POCKET_FUNNEL[] = {0.37, 0.28, 0.23, 0.12}; // of its volume, from the opening down
	constexpr double POCKET_LIP = 1.3, POCKET_END = 0.75;		// their mouth is cut aslant: on one side, 1.3 cm^2 over its width higher; then the air that follows, of its radius
	// Where a tongue shuts the mouth off the throat while the cheeks blow: heaped up under the soft palate.
	constexpr double SHUTTING_TONGUE = (VELUM_PLACE - 14.0) / 22.0, SHUTTING_HEIGHT = 1.0;
	constexpr double TOOTING_HEIGHT = 0.35; // and how high at most it stays while the lips overblow (estimate)
	constexpr double ORGAN_SECONDS = 0.03; // how fast a jaw or a tongue follows, time constant (estimate)
	// The most a mouth grows or shrinks, as the logarithm of its length: twice as long in 60 ms. No flesh does as much (estimate); faster, its
	// resonances cross the whole voice at once and pile up.
	constexpr double FASTEST_STRETCH = 12.0; // 1/s
}
