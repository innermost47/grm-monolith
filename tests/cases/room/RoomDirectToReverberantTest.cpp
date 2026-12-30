// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomDirectToReverberantTest.h"
#include <cmath>
#include <cstdio>
#include <random>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/room/absorption/AirAbsorption.h"
#include "core/engine/CoreConstants.hpp"
#include "core/room/DirectPathDesign.h"
#include "core/room/RoomDSP.h"
#include "core/room/RoomGeometry.h"
#include "support/measure/LevelStatistics.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double MEASURE_SECONDS = 1.0;
		// Hopkins-Stryker is an average over positions; at one position the level of band noise also scatters by
		// the room's own statistics (LevelStatistics: 1.3-2 dB in a small damped room's octave). The network must
		// meet the theory within MAX_ERROR_DB plus COVERAGE standard deviations of that scatter, averaged over the
		// two outputs (two positions), with the random error of a 1 s mean-square estimate, 1 / sqrt(B T)
		// (Bendat & Piersol, Random Data, 2010, eq. 8.122).
		constexpr double MAX_ERROR_DB = 1.0;
		constexpr double COVERAGE = 2.0;
		constexpr double POSITIONS = 2.0;
		constexpr double PURE_TONE_DEVIATION_DB = 5.57;
		constexpr double PURE_TONE_TOLERANCE_DB = 0.01;
		constexpr double SIZES[] = {2.0, 8.0, 20.0, 50.0};
		// Sabine holds for moderate absorption; the room materials stay below about 0.75 (curtains, carpets).
		constexpr double ABSORPTIONS[] = {0.05, 0.25, 0.5};
		constexpr double BANDS_HZ[] = {250.0, 1000.0, 4000.0};
		// The module's distance: the default, and farther than the critical distance of most rooms.
		constexpr double DISTANCES[] = {instrument::ROOM_SOURCE_DISTANCE_DEFAULT, 2.0};
		constexpr double OCTAVE_Q = 1.4142; // an octave-wide band-pass, applied twice
		constexpr unsigned NOISE_SEED = 7;
		constexpr double DECAY_DB = 60.0;

		// Energy of the room's two outputs (summed) for white noise in one octave band, once the reverberation has
		// built up.
		double steadyEnergy(const instrument::RoomConfig &config, double settleSeconds, double bandHz)
		{
			juce::IIRFilter first[2], second[2];
			const auto coefficients = juce::IIRCoefficients::makeBandPass(DEFAULT_SAMPLE_RATE, bandHz, OCTAVE_Q);
			for (int c = 0; c < 2; ++c)
			{
				first[c].setCoefficients(coefficients);
				second[c].setCoefficients(coefficients);
			}
			instrument::RoomDSP room;
			room.applyConfig(config);
			room.prepare(DEFAULT_SAMPLE_RATE);
			std::mt19937 rng(NOISE_SEED);
			std::normal_distribution<double> noise(0.0, 1.0);
			const int settle = static_cast<int>(settleSeconds * DEFAULT_SAMPLE_RATE);
			const int measure = static_cast<int>(MEASURE_SECONDS * DEFAULT_SAMPLE_RATE);
			double energy = 0.0;
			for (int i = 0; i < settle + measure; ++i)
			{
				const double x = noise(rng);
				double l, r;
				room.process(SolvedRoom::firstModule(x, x), l, r);
				const double out[2] = {l, r};
				for (int c = 0; c < 2; ++c)
				{
					const double band = second[c].processSingleSampleRaw(first[c].processSingleSampleRaw(static_cast<float>(out[c])));
					if (i >= settle)
						energy += band * band;
				}
			}
			return energy;
		}
	}

	bool RoomDirectToReverberantTest::run()
	{
		// The scatter model first: a pure tone (variance 1) must give Schroeder's 5.57 dB (Lubman 1974, p. 5).
		const double pureToneDb = LevelStatistics::levelDeviationDb(1.0);
		bool ok = std::abs(pureToneDb - PURE_TONE_DEVIATION_DB) <= PURE_TONE_TOLERANCE_DB;
		std::printf("    [%s] pure tone level scatter %.3f dB (Schroeder %.2f dB)\n", ok ? "ok" : "FAIL", pureToneDb, PURE_TONE_DEVIATION_DB);
		for (double distance : DISTANCES)
		{
			for (double absorption : ABSORPTIONS)
			{
				for (double size : SIZES)
				{
					const instrument::RoomGeometry geometry(size);
					const double r = instrument::DirectPathDesign::distance(geometry, distance, 0.0);
					const auto config = SolvedRoom::make(size, absorption, distance);
					const auto directOnly = SolvedRoom::directOnly(config);
					const auto lateOnly = SolvedRoom::lateOnly(config);
					// The network carries the diffuse field from the end of the image sources' time on.
					const double earlySeconds = instrument::ROOM_REFLECTION_ORDER * geometry.meanFreePath() / instrument::SPEED_OF_SOUND;
					for (double bandHz : BANDS_HZ)
					{
						const double rt60 = geometry.sabineReverbTime(absorption, instrument::AirAbsorption::intensityCoefficient(bandHz));
						// Hopkins-Stryker, the direct sound also losing what the air takes along r (ISO 9613-1), the
						// diffuse field what it has lost by the end of the image sources (-60 dB per T60).
						const double theoryDb = 20.0 * std::log10(geometry.criticalDistance(rt60) / r) - instrument::AirAbsorption::decibelsPerMetre(bandHz) * r +
												DECAY_DB * earlySeconds / rt60;
						const double settle = 1.5 * rt60;
						const double measuredDb = 10.0 * std::log10(steadyEnergy(directOnly, settle, bandHz) / steadyEnergy(lateOnly, settle, bandHz));
						const double bandwidth = LevelStatistics::statisticalBandwidth(DEFAULT_SAMPLE_RATE, bandHz, OCTAVE_Q);
						const double variance = LevelStatistics::relativeVariance(bandwidth, rt60) / POSITIONS + 1.0 / (bandwidth * MEASURE_SECONDS);
						const double scatterDb = LevelStatistics::levelDeviationDb(variance);
						const double toleranceDb = MAX_ERROR_DB + COVERAGE * scatterDb;
						const bool passed = std::abs(measuredDb - theoryDb) <= toleranceDb;
						ok &= passed;
						std::printf("    [%s] room %4.0f m, absorption %.2f, source at %.2f m, %5.0f Hz: direct / reverberant %+6.2f dB, Hopkins-Stryker %+6.2f dB (error %.2f, need <= %.2f: 1 dB + 2 x %.2f scatter)\n",
									passed ? "ok" : "FAIL", size, absorption, r, bandHz, measuredDb, theoryDb, std::abs(measuredDb - theoryDb), toleranceDb, scatterDb);
					}
				}
			}
		}
		return ok;
	}
}
