// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include "core/gestures/GestureConstants.hpp"
#include "models/gestures/GestureRoute.hpp"

namespace instrument
{
	// Stored choice indices. Append new waveforms after existing ones.
	enum LfoWave
	{
		WaveSine = 0,
		WaveTriangle,
		WaveSaw,
		WaveSquare,
		WaveChaos,
		WaveSmoothHold,
		LFO_WAVE_COUNT
	};

	constexpr int LFO_SYNC_DIVISION_COUNT = 9;

	constexpr const char *LFO_TRIPLET_ID = "lfo_triplet";

	constexpr double straightQuarterNotes(int division)
	{
		switch (division)
		{
		case 0: return 32.0;   // 8 bars
		case 1: return 16.0;   // 4 bars
		case 2: return 8.0;    // 2 bars
		case 3: return 4.0;    // 1 bar
		case 4: return 2.0;    // half note
		case 5: return 1.0;    // quarter note
		case 6: return 0.5;    // eighth note
		case 7: return 0.25;   // sixteenth note
		default: return 0.125; // thirty-second note
		}
	}

	constexpr double lfoSyncQuarterNotes(int division, bool triplet = false, double barQuarters = 4.0)
	{
		const double length = straightQuarterNotes(division) * (division >= 0 && division <= 3 ? barQuarters / 4.0 : 1.0);
		return length * (triplet ? 2.0 / 3.0 : 1.0);
	}

	inline const char *lfoSyncDivisionLabel(int division)
	{
		static constexpr const char *labels[LFO_SYNC_DIVISION_COUNT] = {
			"8 bars", "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32"};
		return labels[division < 0 ? 0 : (division >= LFO_SYNC_DIVISION_COUNT ? LFO_SYNC_DIVISION_COUNT - 1 : division)];
	}

	inline double lfoSyncRateHz(int division, double bpm, bool triplet = false, double barQuarters = 4.0)
	{
		return bpm / (60.0 * lfoSyncQuarterNotes(division, triplet, barQuarters));
	}

	struct LfoParams
	{
		int wave = 0;
		double rate = 2.0;
		double depth = 0.0;
		bool syncToBpm = false;
		int syncDivision = 5; // quarter note, matching 2 Hz at 120 BPM
		bool triplet = false;
		double barQuarters = 4.0;
		std::array<GestureRoute, gestures::ROUTES> routes{};

		bool aims() const
		{
			return std::any_of(routes.begin(), routes.end(), [](const GestureRoute &route) { return route.target != LfoNone; });
		}
	};
}
