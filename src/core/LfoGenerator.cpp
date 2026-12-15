// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/LfoGenerator.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		enum LfoWave
		{
			WaveSine = 0,
			WaveTriangle,
			WaveSaw,
			WaveSquare,
			WaveChaos
		};
	}

	void LfoGenerator::seed(unsigned value)
	{
		rng.seed(value);
	}

	void LfoGenerator::reset()
	{
		phase = 0.0;
		chaosVal = chaosDist(rng);
		syncCycleInitialized = false;
	}

	bool LfoGenerator::isActive(const LfoParams &p)
	{
		return p.target != 0 && p.depth > LFO_MIN_DEPTH;
	}

	double LfoGenerator::advance(const LfoParams &p, double elapsedSeconds, double transportPpq, double bpm)
	{
		bool wrapped = false;
		if (p.syncToBpm && bpm > 0.0)
		{
			const double cycles = transportPpq / lfoSyncQuarterNotes(p.syncDivision);
			const double cycle = std::floor(cycles);
			phase = cycles - cycle;
			const auto syncCycle = static_cast<std::int64_t>(cycle);
			wrapped = !syncCycleInitialized || syncCycle != lastSyncCycle;
			lastSyncCycle = syncCycle;
			syncCycleInitialized = true;
		}
		else
		{
			syncCycleInitialized = false;
			phase += p.rate * elapsedSeconds;
			wrapped = phase >= 1.0;
			if (wrapped)
				phase -= std::floor(phase);
		}

		double val = 0.0;
		switch (p.wave)
		{
		case WaveSine:
			val = std::sin(phase * 2.0 * PI);
			break;
		case WaveTriangle:
			val = 2.0 * std::abs(2.0 * phase - 1.0) - 1.0;
			break;
		case WaveSaw:
			val = 2.0 * (phase - 0.5);
			break;
		case WaveSquare:
			val = (phase < 0.5) ? 1.0 : -1.0;
			break;
		case WaveChaos:
			if (wrapped)
				chaosVal = chaosDist(rng);
			val = chaosVal;
			break;
		default:
			break;
		}

		return val * p.depth;
	}
}
