// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/GraphicEqualizerTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/engine/CoreConstants.hpp"
#include "core/room/absorption/AbsorptionFilter.h"
#include "core/room/absorption/AirAbsorption.h"
#include "core/room/GraphicEqualizerDesign.h"
#include "core/room/RoomGeometry.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using instrument::ROOM_BANDS;
		// The accurate cascade graphic equalizer is specified within 1 dB for command gains of +-12 dB (Valimaki &
		// Liski 2017); a gentle curve, like a room's, must be ten times closer.
		constexpr double MAX_EXTREME_ERROR_DB = 1.0;
		constexpr double MAX_GENTLE_ERROR_DB = 0.1;
		constexpr double MAX_LOSS_ERROR = 0.05; // 5 % of a line's loss per pass, so of its reverberation time
		constexpr int GRID_STEPS = 4;

		bool check(const char *label, const instrument::GraphicEqualizerDesign::BandGains &target, double maxErrorDb)
		{
			instrument::GraphicEqualizerDesign::Sections sections;
			instrument::GraphicEqualizerDesign::design(target, DEFAULT_SAMPLE_RATE, sections);
			double worst = 0.0;
			std::printf("    %-28s", label);
			for (int b = 0; b < ROOM_BANDS; ++b)
			{
				const double error = instrument::GraphicEqualizerDesign::responseDb(sections, instrument::ROOM_BAND_CENTRES_HZ[b], DEFAULT_SAMPLE_RATE) - target[b];
				worst = std::max(worst, std::abs(error));
				std::printf(" %+6.3f", error);
			}
			const bool passed = worst <= maxErrorDb;
			std::printf("  [%s] worst %.3f dB (need <= %.1f)\n", passed ? "ok" : "FAIL", worst, maxErrorDb);
			return passed;
		}
	}

	bool GraphicEqualizerTest::run()
	{
		std::printf("    errors at the band centres, dB (31 Hz ... 16 kHz):\n");
		bool ok = true;
		const instrument::GraphicEqualizerDesign::BandGains zigzag = {12, -12, 12, -12, 12, -12, 12, -12, 12, -12};
		ok &= check("zigzag +-12 dB", zigzag, MAX_EXTREME_ERROR_DB);
		const instrument::GraphicEqualizerDesign::BandGains small = {0.3, 0.3, 0.3, 0.3, 0.3, 0.2, 0.1, -0.2, -0.6, -1.0};
		ok &= check("small slope", small, MAX_GENTLE_ERROR_DB);

		// Every delay of the room (its lines and their decay all-passes) meets its loss per pass, -60 L / (fs T60):
		// relative error of the loss (so of the reverberation time it gives). The largest room has the strongest air absorption.
		for (double size : {2.0, 8.0, 50.0})
		{
			for (double absorption : {0.05, 0.25, 0.5})
			{
				const auto room = SolvedRoom::make(size, absorption);
				const instrument::RoomGeometry geometry(size);
				double worstPerBand[ROOM_BANDS] = {};
				for (int d = 0; d < 2 * instrument::ROOM_LINES; ++d)
				{
					const int i = d % instrument::ROOM_LINES;
					const bool line = d < instrument::ROOM_LINES;
					const int length = line ? room.line_lens[i] : room.decay_lens[i];
					const instrument::LineLoss &loss = line ? room.loss[i] : room.decay_loss[i];
					const double broadbandDb = 20.0 * std::log10(loss.gain);
					// A fine grid inside each band (third of an octave either side of its centre), not just the centres.
					for (int b = 0; b < ROOM_BANDS; ++b)
					{
						for (int k = -GRID_STEPS; k <= GRID_STEPS; ++k)
						{
							const double f = instrument::ROOM_BAND_CENTRES_HZ[b] * std::pow(2.0, k / (3.0 * GRID_STEPS));
							if (f > instrument::ROOM_BAND_CENTRES_HZ[ROOM_BANDS - 1]) // beyond hearing, the air's law extrapolated
								continue;
							const double t60 = geometry.sabineReverbTime(absorption, instrument::AirAbsorption::intensityCoefficient(f));
							const double target = -60.0 * length / (DEFAULT_SAMPLE_RATE * t60);
							const double actual = broadbandDb + instrument::AbsorptionFilter::responseDb(loss.pole, loss.eq, f, DEFAULT_SAMPLE_RATE);
							worstPerBand[b] = std::max(worstPerBand[b], std::abs(actual / target - 1.0));
						}
					}
				}
				double worst = 0.0;
				std::printf("    room %4.0f m, absorption %.2f, worst loss error per band (%%):", size, absorption);
				for (double w : worstPerBand)
				{
					std::printf(" %5.1f", 100.0 * w);
					worst = std::max(worst, w);
				}
				const bool passed = worst <= MAX_LOSS_ERROR;
				ok &= passed;
				std::printf("  [%s] (need <= %.0f %%)\n", passed ? "ok" : "FAIL", 100.0 * MAX_LOSS_ERROR);
			}
		}
		return ok;
	}
}
