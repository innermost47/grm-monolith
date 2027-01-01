// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/Phrasing.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		// The voice of whoever moves an arm peaks as it is stopped, which is the beat itself, 0 to 200 ms before it is fully stretched; the note then
		// rises by about 3.5 Hz (Pouw, Harrison & Dixon, Ann. N.Y. Acad. Sci. 1491, 2021), what some 80 Pa do to it. Here at its most, twice that.
		constexpr double ARM = 0.27, COMES = 0.12, GOES = 0.16; // of the pressure of a sung note, s, s
		constexpr double FIRST = 1.0, HALF = 0.8, OTHERS = 0.55; // of a beat in its bar (estimates)
		// The pressure falls at the end of what is stated (Herman, Beckman & Honda, ICSLP 1996): over how long, an estimate.
		constexpr double LAST = 0.45; // s
		constexpr double OPEN = 0.3, FULLEST = 0.35; // of the breath, s: the swell of a note (estimates)

		double weight(int beat, int beats)
		{
			beat %= beats;
			return beat == 0 ? FIRST : beats % 2 == 0 && beats > 2 && beat == beats / 2 ? HALF : OTHERS;
		}
		double bump(double away) { return std::exp(-away * away); }
	}

	double Phrasing::hand(const BarClock &clock)
	{
		const int beats = static_cast<int>(std::lround(clock.beats));
		if (!clock.heard || clock.seconds <= 0.0 || beats < 1 || clock.bars < 0.0)
			return 0.0;
		const double one = clock.seconds / beats, at = clock.bars * beats, last = std::floor(at), since = (at - last) * one, left = one - since;
		const int beat = static_cast<int>(static_cast<long long>(last) % beats);
		return ARM * (weight(beat, beats) * bump(since / GOES) + weight(beat + 1, beats) * bump(left / COMES));
	}

	double Phrasing::swell(double since)
	{
		const double x = std::max(0.0, since) / FULLEST;
		return OPEN * x * x * std::exp(2.0 * (1.0 - x));
	}

	double Phrasing::ending(const BarClock &clock)
	{
		if (clock.rest < 0.0 || clock.rest >= LAST)
			return 0.0;
		const double x = 1.0 - clock.rest / LAST;
		return x * x * (3.0 - 2.0 * x);
	}
}
