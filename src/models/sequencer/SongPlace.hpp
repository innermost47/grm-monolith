// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	// Where the song is, as a musician counts it: the bar and the beat, from 0. A beat is the lower figure of the signature.
	struct SongPlace
	{
		int bar = -1, beat = 0; // bar -1: at rest

		static constexpr double EARLY = 1e-9; // of a beat: a place reached by adding up blocks
		static double beatQuarters(const SequencerGrid &grid) { return 4.0 / grid.denominator(); }

		static SongPlace at(const TransportState &transport)
		{
			if (!transport.playing)
				return {};
			// The bar the count starts from is itself somewhere in the song.
			const double barQuarters = transport.grid.barQuarters();
			const double elapsed = (transport.ppq - transport.barOrigin) / barQuarters;
			const double bar = std::floor(elapsed + EARLY);
			const int beat = static_cast<int>(std::floor((elapsed - bar) * transport.grid.numerator() + EARLY));
			return {static_cast<int>(bar + std::round(transport.barOrigin / barQuarters)), std::min(std::max(beat, 0), transport.grid.numerator() - 1)};
		}

		// In one number, for the thread that shows it.
		int packed() const { return bar < 0 ? -1 : bar * BEATS + beat; }
		static SongPlace unpacked(int value) { return value < 0 ? SongPlace{} : SongPlace{value / BEATS, value % BEATS}; }
		static constexpr int BEATS = 64;
	};
}
