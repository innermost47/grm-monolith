// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/SungPitch.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/winds/VocalConstants.hpp"

namespace instrument
{
	namespace { constexpr double ARRIVED = 1e-3; } // octaves: a cent or so

	void SungPitch::start(int singer, double hz, double depth, double sampleRate, double drifts)
	{
		step = vocal::PITCH_REFRESH_SAMPLES / sampleRate;
		slideKeep = std::exp(-step / vocal::SLIDE_SECONDS);
		// The section takes neither its vibrato nor its drift from one another.
		vibratoRate = VIBRATO_RATE_HZ * (1.0 + vocal::VIBRATO_RATE_SPREAD * singer);
		vibratoCents = depth;
		drifting = drifts;
		offset = vocal::DRIFT_SINGER_OFFSET * singer;
		seconds = began = swung = 0.0;
		target = std::log2(hz);
		current = target - vocal::SCOOP_CENTS / CENTS_PER_OCTAVE;
		countdown = 0;
	}

	void SungPitch::join(double hz, double depth)
	{
		vibratoCents = depth;
		began = seconds;
		aim(hz);
	}

	void SungPitch::aim(double hz)
	{
		target = std::log2(hz);
	}

	void SungPitch::refresh()
	{
		seconds += step;
		current = target + (current - target) * slideKeep;
		double drift = 0.0;
		for (double rate : vocal::DRIFT_RATES_HZ)
			drift += std::sin(2.0 * PI * rate * (seconds + offset));
		const double settled = std::clamp((seconds - began - vocal::VIBRATO_DELAY_SECONDS) / vocal::VIBRATO_GROWTH_SECONDS, 0.0, 1.0);
		const double wanted = settled * vibratoCents;
		swung = wanted > swung ? wanted : wanted + (swung - wanted) * slideKeep; // it goes out with the slide
		const double cents = swung * std::sin(2.0 * PI * vibratoRate * (seconds + offset));
		hertz = std::exp2(current + cents / CENTS_PER_OCTAVE) * (1.0 + vocal::DRIFT_DEPTH * drifting * drift);
	}

	double SungPitch::muscles() const { return std::exp2(std::abs(current - target) < ARRIVED ? target : current); }

	double SungPitch::next()
	{
		if (--countdown < 0)
		{
			refresh();
			countdown = vocal::PITCH_REFRESH_SAMPLES - 1;
		}
		return hertz;
	}
}
