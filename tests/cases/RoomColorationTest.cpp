// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/RoomColorationTest.h"
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/CoreConstants.hpp"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/RoomDSP.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr int FIRST_NOTE = 36;
		constexpr int NOTE_COUNT = 48;
		constexpr double SETTLE_SECONDS = 1.0;
		constexpr double MEASURE_SECONDS = 0.5;
		// Regression guard on the per-channel level spread. Measured on 01/12/2026: original 4-line FDN
		// 3.86-7.85 dB, symmetric input/taps 3.91-7.08 dB. Lowering it is part of the sound quality ticket.
		constexpr double MAX_SPREAD_DB = 7.5;

		double standardDeviation(const std::vector<double> &v)
		{
			double mean = 0.0;
			for (double x : v)
				mean += x;
			mean /= static_cast<double>(v.size());
			double var = 0.0;
			for (double x : v)
				var += (x - mean) * (x - mean);
			return std::sqrt(var / static_cast<double>(v.size()));
		}
	}

	bool RoomColorationTest::run()
	{
		bool ok = true;
		for (float size : {2.0f, 8.0f, 20.0f})
		{
			auto settings = instrument::ParameterRegistry::defaults();
			settings.values["coup_room"] = size;
			instrument::Model model;
			instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model);

			std::vector<double> levelsL, levelsR;
			for (int n = FIRST_NOTE; n < FIRST_NOTE + NOTE_COUNT; ++n)
			{
				const double freq = instrument::A4_FREQUENCY * std::pow(2.0, (n - instrument::A4_MIDI_NOTE) / instrument::SEMITONES_PER_OCTAVE);
				instrument::RoomDSP room;
				room.applyConfig(model.room);
				room.prepare(DEFAULT_SAMPLE_RATE);

				const int settle = static_cast<int>(SETTLE_SECONDS * DEFAULT_SAMPLE_RATE);
				const int measure = static_cast<int>(MEASURE_SECONDS * DEFAULT_SAMPLE_RATE);
				double energyL = 0.0, energyR = 0.0;
				for (int i = 0; i < settle + measure; ++i)
				{
					const double x = std::sin(2.0 * instrument::PI * freq * i / DEFAULT_SAMPLE_RATE);
					double l, r;
					room.process(x, x, l, r);
					if (i >= settle)
					{
						energyL += l * l;
						energyR += r * r;
					}
				}
				levelsL.push_back(10.0 * std::log10(energyL));
				levelsR.push_back(10.0 * std::log10(energyR));
			}

			const double spreadL = standardDeviation(levelsL);
			const double spreadR = standardDeviation(levelsR);
			const bool passed = spreadL <= MAX_SPREAD_DB && spreadR <= MAX_SPREAD_DB;
			ok &= passed;
			std::printf("[%s] room %4.0f m: level spread over %d semitones  L %.2f dB  R %.2f dB\n",
						passed ? "PASS" : "FAIL", size, NOTE_COUNT, spreadL, spreadR);
		}
		return ok;
	}
}
