// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/DirectPathTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/room/absorption/AbsorptionFilter.h"
#include "core/room/absorption/AirAbsorption.h"
#include "core/engine/CoreConstants.hpp"
#include "core/room/DirectPathDesign.h"
#include "core/room/RoomDSP.h"
#include "core/room/RoomGeometry.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double ROOM_SIZE = 50.0; // large enough for every distance below
		constexpr double ABSORPTION = 0.25;
		constexpr double DISTANCES[] = {instrument::ROOM_SOURCE_DISTANCE_MIN, instrument::ROOM_SOURCE_DISTANCE_DEFAULT, 2.0, 10.0, 25.0};
		constexpr double MAX_DELAY_ERROR_SAMPLES = 2.0; // the equalizer's own group delay
		constexpr double MAX_DC_ERROR = 1e-3;			// relative
		// The air's loss along r against ISO 9613-1, octave centres 125 Hz to 16 kHz: within 0.1 dB, or 5 % of a
		// larger loss.
		constexpr double AIR_TOLERANCE_DB = 0.1;
		constexpr double AIR_TOLERANCE_SHARE = 0.05;
		constexpr double CLAMP_TOLERANCE = 1e-12;

		// The first module's direct sound alone, for a unit impulse.
		std::vector<double> impulseResponse(const instrument::RoomConfig &config, int length)
		{
			instrument::RoomDSP room;
			room.applyConfig(SolvedRoom::directOnly(config));
			room.prepare(DEFAULT_SAMPLE_RATE);
			std::vector<double> response;
			for (int i = 0; i < length; ++i)
			{
				double l, r;
				room.process(SolvedRoom::firstModule(i == 0 ? 1.0 : 0.0, 0.0), l, r);
				response.push_back(l);
			}
			return response;
		}

		bool checkDelayAndSpreading(double distance)
		{
			const auto config = SolvedRoom::make(ROOM_SIZE, ABSORPTION, distance);
			const double delay = distance / instrument::SPEED_OF_SOUND * DEFAULT_SAMPLE_RATE;
			const auto response = impulseResponse(config, static_cast<int>(delay) + static_cast<int>(DEFAULT_SAMPLE_RATE / 10));
			const auto peak = std::max_element(response.begin(), response.end(), [](double a, double b) { return std::abs(a) < std::abs(b); });
			const double peakAt = static_cast<double>(peak - response.begin());
			double dc = 0.0;
			for (double h : response)
				dc += h;
			const double dcError = std::abs(dc * distance - 1.0);
			const bool ok = std::abs(peakAt - delay) <= MAX_DELAY_ERROR_SAMPLES && dcError <= MAX_DC_ERROR;
			std::printf("    [%s] source at %5.2f m: arrives after %.1f samples (r/c: %.1f), DC gain x r = %.5f (1/r)\n", ok ? "ok" : "FAIL",
						distance, peakAt, delay, dc * distance);
			return ok;
		}

		bool checkAir(double distance)
		{
			const auto config = SolvedRoom::make(ROOM_SIZE, ABSORPTION, distance);
			const auto &loss = config.direct_loss[0];
			bool ok = true;
			double worst = 0.0;
			for (int b = instrument::SURFACE_TABLE_FIRST_ROOM_BAND; b < instrument::ROOM_BANDS; ++b)
			{
				const double f = instrument::ROOM_BAND_CENTRES_HZ[b];
				const double designed = 20.0 * std::log10(loss.gain) + instrument::AbsorptionFilter::responseDb(loss.pole, loss.eq, f, DEFAULT_SAMPLE_RATE);
				const double iso = -instrument::AirAbsorption::decibelsPerMetre(f) * distance;
				const double error = std::abs(designed - iso);
				worst = std::max(worst, error);
				ok &= error <= std::max(AIR_TOLERANCE_DB, AIR_TOLERANCE_SHARE * std::abs(iso));
			}
			std::printf("    [%s] source at %5.2f m: air loss 125 Hz - 16 kHz within %.3f dB of ISO 9613-1 (16 kHz: %.2f dB)\n", ok ? "ok" : "FAIL",
						distance, worst, -instrument::AirAbsorption::decibelsPerMetre(16000.0) * distance);
			return ok;
		}

		bool checkInsideRoom()
		{
			const instrument::RoomGeometry small(instrument::ROOM_SIZE_MIN), large(instrument::ROOM_SIZE_MAX);
			// 2 x 1.5 m room, listener 0.375 m from the back wall: the front wall 1.125 m ahead, the side walls 1 m away.
			const double ahead = instrument::DirectPathDesign::distance(small, instrument::ROOM_SOURCE_DISTANCE_MAX, 0.0);
			const double aside = instrument::DirectPathDesign::distance(small, instrument::ROOM_SOURCE_DISTANCE_MAX, 1.0);
			const double near = instrument::DirectPathDesign::distance(small, instrument::ROOM_SOURCE_DISTANCE_DEFAULT, 0.0);
			// 50 x 37.5 m: the front wall 28.125 m ahead.
			const double far = instrument::DirectPathDesign::distance(large, instrument::ROOM_SOURCE_DISTANCE_MAX, 0.0);
			const double clearance = instrument::ROOM_SOURCE_WALL_CLEARANCE;
			const bool ok = std::abs(ahead - (1.125 - clearance)) < CLAMP_TOLERANCE && std::abs(aside - (1.0 - clearance)) < CLAMP_TOLERANCE &&
							std::abs(near - instrument::ROOM_SOURCE_DISTANCE_DEFAULT) < CLAMP_TOLERANCE && std::abs(far - (28.125 - clearance)) < CLAMP_TOLERANCE;
			std::printf("    [%s] sources held inside the room: 2 m room %.3f m ahead, %.3f m aside, default %.2f m kept; 50 m room %.3f m ahead\n",
						ok ? "ok" : "FAIL", ahead, aside, near, far);
			return ok;
		}
	}

	bool DirectPathTest::run()
	{
		bool ok = true;
		for (double distance : DISTANCES)
			ok &= checkDelayAndSpreading(distance);
		for (double distance : DISTANCES)
			ok &= checkAir(distance);
		ok &= checkInsideRoom();
		return ok;
	}
}
