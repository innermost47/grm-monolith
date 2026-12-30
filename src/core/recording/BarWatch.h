// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include "models/recording/BarPlace.hpp"
#include "models/recording/TakeTempo.hpp"

namespace instrument
{
	// Notes the bars that go by while a take is recorded, block after block. The audio thread writes, whoever closes the take reads.
	class BarWatch
	{
	public:
		void begin(double sampleRate)
		{
			found = {};
			rate = sampleRate;
		}
		void pass(const BarPlace &place, std::int64_t at) // the frame of the take where the block begins
		{
			if (!place.playing || place.bpm <= 0.0 || place.barQuarters <= 0.0)
				return;
			const double perQuarter = rate * 60.0 / place.bpm, origin = static_cast<double>(at) - place.inside * perQuarter;
			if (!found.known())
			{
				found.bpm = place.bpm;
				found.barQuarters = place.barQuarters;
				found.origin = std::llround(origin);
				return;
			}
			const double off = std::remainder(origin - static_cast<double>(found.origin), perQuarter * place.barQuarters);
			if (std::abs(place.bpm - found.bpm) > 1.0e-3 || place.barQuarters != found.barQuarters || std::abs(off) > SLACK * rate)
				found.steady = false;
		}
		const TakeTempo &tempo() const { return found; }

	private:
		static constexpr double SLACK = 0.005; // s: a clock that follows another breathes a little
		TakeTempo found;
		double rate = 0.0;
	};
}
