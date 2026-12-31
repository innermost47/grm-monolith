// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/voice/VocalAnatomy.hpp"

// The air of a mouth that speaks, worked out slice by slice (AirTube). Where no figure was found, the comment says "estimate".
namespace instrument::airway
{
	constexpr double SPRING = anatomy::AIR_DENSITY * anatomy::SOUND_SPEED * anatomy::SOUND_SPEED; // Pa, of air that is squeezed
	constexpr double SHUT = 1e-8;		 // m^2, a ten thousandth of a square centimetre: nothing gets through
	constexpr double SLIPS = 3e-5;		 // m^2: from so thin a place the last air slips away, it is not crushed
	constexpr double WALL_STIFFNESS = 8.45e5; // N/m^3, a relaxed cheek (Ishizaka, French & Flanagan 1975)
	// Friction on the walls grows as the root of the frequency: here that of LOW, joined around BETWEEN by what is missing at HIGH.
	constexpr double LOW = 300.0, HIGH = 5000.0, BETWEEN = 1800.0; // Hz
	constexpr double HEAT = 1.45;		 // the heat lost to the walls comes on top of the friction (Flanagan 1972)
	constexpr double THINNEST = 8.0;	 // no eddy is smaller than the passage over this (estimate)
	constexpr double EDDIES = 20000.0;	 // Hz: a jet as long as it is here does not hiss as one above that (estimate)
	constexpr double FLESH = 0.0025;	 // s: walls have a weight, neither their place nor their speed jumps (estimate)
	constexpr double ORDERS = 0.001;	 // s between two orders: a muscle slides from one to the next, or the steps would be heard as a note of 1000 Hz
	constexpr double CONTACT = 0.0015;	 // s: two soft surfaces meet here and there, then all over (estimate)
	constexpr double SHORTEST = 0.0024;	 // m, of one slice: a small child whose larynx rises as far as it goes. Sound must not cross it in one sample.
	// The two rows of teeth, the lower one on the jaw. All the air passes between them, or by the thin gaps they leave shut, and a jet only
	// hisses if they are close enough to stand in its way (Shadle 1990; Howe & McGowan 2005; Mooshammer 2007).
	constexpr int TEETH = 40, LAST_TOOTH = 41, FRONT = 34; // slices: from FRONT on, a jet reaches them
	constexpr double TEETH_ROW = 3.2, SHUT_GAP = 0.10, HISS_GAP = 0.30; // cm: how wide the front row is, what stays open jaw shut, how far a jet still strikes (estimates)
}
