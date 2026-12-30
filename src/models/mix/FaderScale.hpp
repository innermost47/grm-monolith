// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace instrument
{
	// Where a level stands along a fader: the cube root of the amplitude, so that the decibels one plays with have most of
	// the travel and silence is at the bottom.
	struct FaderScale
	{
		double topDb = 0.0;

		static constexpr double POWER = 3.0, SILENCE_DB = -140.0;
		static constexpr std::array<int, 9> MARKS{12, 6, 0, -6, -12, -20, -30, -40, -60}; // dB, written beside the travel

		double shareOfGain(double gain) const { return std::clamp(std::pow(std::max(0.0, gain) * std::pow(10.0, -topDb / 20.0), 1.0 / POWER), 0.0, 1.0); }
		double shareOfDb(double db) const { return shareOfGain(std::pow(10.0, db / 20.0)); }
		double gainAt(double share) const { return std::pow(std::clamp(share, 0.0, 1.0), POWER) * std::pow(10.0, topDb / 20.0); }
		double dbAt(double share) const { return share <= 0.0 ? SILENCE_DB : 20.0 * std::log10(gainAt(share)); }
	};
}
