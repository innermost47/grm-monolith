// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>

namespace instrument
{
	// What a flute gives to whoever writes for it: the lowest note of its pipe, and what the breath makes of a fingering.
	struct FluteFingers
	{
		bool there = false;	  // the track has a flute
		bool holes = false;	  // finger holes on one pipe: every stage of the breath has the same fingerings
		bool natural = false; // no holes: its harmonics alone
		bool stopped = false; // closed at its end: its harmonics are the odd ones
		double lowest = 0.0;  // key of the whole pipe

		int stage() const { return stopped ? 19 : 12; } // semitones to the next one, the twelfth or the octave
		int first() const { return static_cast<int>(std::lround(lowest)); }
		// How many stages over the lowest fingerings a key is: below 0, the pipe is too short for it.
		int stageOf(int key) const { return static_cast<int>(std::floor(static_cast<double>(key - first()) / stage())); }
		int fingering(int key) const { return key - stage() * stageOf(key); }
		int step() const { return stopped ? 2 : 1; } // between two of its harmonics
		// The harmonic a pipe without holes gives for a key (Flutes::harmonic), and the key it is nearest to.
		int harmonicOf(int key) const
		{
			const double times = std::max(1.0, std::exp2((key - lowest) / 12.0));
			const int below = 1 + step() * static_cast<int>((times - 1.0) / step()), above = below + step();
			return times * times < static_cast<double>(below) * above ? below : above;
		}
		int keyOf(int harmonic) const { return static_cast<int>(std::lround(lowest + 12.0 * std::log2(static_cast<double>(harmonic)))); }
		// How many semitones over what the fingers ask a breath over the line gives.
		float climb(int key) const
		{
			if (!natural)
				return static_cast<float>(stage());
			const int now = harmonicOf(key);
			return static_cast<float>(12.0 * std::log2(static_cast<double>(now + step()) / now));
		}
		bool operator==(const FluteFingers &o) const { return there == o.there && holes == o.holes && natural == o.natural && stopped == o.stopped && lowest == o.lowest; }
	};
}
