// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include "core/player/voice/VocalAnatomy.hpp"
#include "models/winds/MouthBuild.hpp"
#include "models/winds/Singer.hpp"

// The mouths of three people who speak, each found with the places of their vowels from the resonances measured on people of their kind (SpokenSounds.cpp).
// At rest, 17.2, 14.4 and 12.4 cm from the folds to the lips.
namespace instrument::people
{
	constexpr MouthBuild BUILDS[SINGER_COUNT] = {{}, {0.756, 0.748, 0.927, 0.862}, {0.663, 0.641, 0.802, 0.620}};
	constexpr double TEETH[SINGER_COUNT] = {1.0, 0.929, 0.788}; // how much smaller the way between theirs is

	// m^2, what stays open between the cartilages behind the folds, whoever sings or speaks: a slit most women have and few men (Hanson & Chuang 1999:
	// 0 to 10 mm^2), usual in children (Patel 2012), who let the least air through (Stathopoulos & Sapienza 1993). Within these, estimates: it takes
	// from the folds a good part of what the air gives them (Zanartu et al. 2014), and a little wider, a soft u that is held trembles.
	constexpr double CHINKS[SINGER_COUNT] = {2e-7, 2.0e-6, 1.1e-6};
	constexpr double EASY_GAPS[SINGER_COUNT] = {8e-6, 1.5e-5, 1.2e-5}; // m, half the gap behind the folds of a voice at ease (estimates)
	// The note of a word said alone, so stressed: 131, 220 and 237 Hz (Hillenbrand et al., JASA 97, 1995). In a sentence the others are lower, by about a
	// third for a plain key (estimate).
	constexpr int STRESSED[SINGER_COUNT] = {48, 57, 58};
	constexpr double PLAIN_BELOW = 3.0; // semitones
	constexpr double UNSURE[SINGER_COUNT] = {1.0, 1.0, 1.7}; // a child settles late, at 12 to 15 years (Lee, Potamianos & Narayanan 1999; how much, an estimate)

	// Where a place of the man's mouth is in theirs, in slices from the folds, and how much larger what spreads there is in theirs.
	struct Slice { double place, larger; };
	constexpr Slice sliceOf(int who, double place)
	{
		constexpr double PARTS[] = {100.0 * anatomy::EPILARYNX, 0.0, 100.0 * anatomy::MOUTH}, WHOLE = 17.2; // cm; what is left is the throat
		const auto &b = BUILDS[who];
		const double tube = PARTS[0], throat = WHOLE - PARTS[0] - PARTS[2], at = place / 44.0 * WHOLE;
		const double all = tube * b.larynx + throat * b.throat + PARTS[2] * b.mouth;
		const double there = at < tube ? at * b.larynx : at < tube + throat ? tube * b.larynx + (at - tube) * b.throat : tube * b.larynx + throat * b.throat + (at - tube - throat) * b.mouth;
		return {std::min(there / all, 1.0) * 44.0, WHOLE / all};
	}
}
