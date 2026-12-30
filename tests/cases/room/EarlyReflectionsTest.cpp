// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/EarlyReflectionsTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iterator>
#include <vector>
#include "core/room/absorption/AbsorptionFilter.h"
#include "core/engine/CoreConstants.hpp"
#include "core/room/DirectPathDesign.h"
#include "core/room/RoomAcoustics.h"
#include "core/room/RoomDSP.h"
#include "core/room/RoomGeometry.h"
#include "core/room/RoomLossDesign.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double ROOM_SIZE = 8.0;
		constexpr double ABSORPTION = 0.25;
		constexpr double DISTANCE = 0.5;
		constexpr double RESPONSE_SECONDS = 0.1;
		// An arrival is read over the samples its fractional delay and the air's one-pole spread it on.
		constexpr int ARRIVAL_HALF_WIDTH = 4;
		// The level of a reflection against 1/r and sqrt(1 - alpha): the air takes a few hundredths of a dB over a few
		// metres, the one-pole that stands for it spreads the impulse.
		constexpr double LEVEL_TOLERANCE_DB = 0.5;
		// What is left where a reflection must not be: a floor that absorbs everything, the far channel of a
		// reflection from the side.
		constexpr double ABSENT_DB = -60.0;
		constexpr double SIDE_SEPARATION_DB = -40.0;
		constexpr double FEED_TOLERANCE_DB = 0.2;
		constexpr double DECAY_DB = 60.0;

		struct Response
		{
			std::vector<double> left, right;
		};

		// The first module's early reflections alone, for a unit impulse from its source.
		Response impulseResponse(const instrument::RoomConfig &config)
		{
			instrument::RoomDSP dsp;
			dsp.applyConfig(SolvedRoom::earlyOnly(config));
			dsp.prepare(DEFAULT_SAMPLE_RATE);
			Response response;
			const int length = static_cast<int>(RESPONSE_SECONDS * DEFAULT_SAMPLE_RATE);
			for (int i = 0; i < length; ++i)
			{
				instrument::SpotSignals in;
				in.source[0] = i == 0 ? 1.0 : 0.0;
				double l, r;
				dsp.process(in, l, r);
				response.left.push_back(l);
				response.right.push_back(r);
			}
			return response;
		}

		// The energy of an arrival's amplitude: the sum of the samples its fractional delay spreads it on (an
		// interpolated impulse keeps its sum, not its energy).
		double energyAround(const std::vector<double> &x, double path)
		{
			const int centre = static_cast<int>(std::lround(path / instrument::SPEED_OF_SOUND * DEFAULT_SAMPLE_RATE));
			double sum = 0.0;
			for (int i = std::max(0, centre - ARRIVAL_HALF_WIDTH); i <= centre + ARRIVAL_HALF_WIDTH && i < static_cast<int>(x.size()); ++i)
				sum += x[static_cast<size_t>(i)];
			return sum * sum;
		}

		double energyBefore(const Response &response, double path)
		{
			const int end = static_cast<int>(path / instrument::SPEED_OF_SOUND * DEFAULT_SAMPLE_RATE) - ARRIVAL_HALF_WIDTH;
			double e = 0.0;
			for (int i = 0; i < end; ++i)
				e += response.left[static_cast<size_t>(i)] * response.left[static_cast<size_t>(i)] +
					 response.right[static_cast<size_t>(i)] * response.right[static_cast<size_t>(i)];
			return e;
		}

		double db(double energy) { return 10.0 * std::log10(energy + 1e-300); }

		// The test room, each kind of surface absorbing alike in every band, every module at DISTANCE and this pan.
		instrument::RoomConfig room(double walls, double floor, double ceiling, double pan)
		{
			instrument::RoomAbsorption::SurfaceAbsorption surfaces;
			const double alpha[instrument::ROOM_SURFACE_COUNT] = {walls, floor, ceiling};
			for (int s = 0; s < instrument::ROOM_SURFACE_COUNT; ++s)
				std::fill(std::begin(surfaces[s]), std::end(surfaces[s]), alpha[s]);
			return SolvedRoom::make(ROOM_SIZE, surfaces, DISTANCE, pan);
		}

		// The first reflection of a source straight ahead at ear height is the floor's, sqrt(r^2 + (2 h)^2) long.
		bool checkFloorReflection()
		{
			const double floorPath = std::hypot(DISTANCE, 2.0 * instrument::ROOM_EAR_HEIGHT);
			const auto response = impulseResponse(room(ABSORPTION, ABSORPTION, ABSORPTION, 0.0));
			const double measuredDb = db(energyAround(response.left, floorPath) + energyAround(response.right, floorPath));
			const double expectedDb = db((1.0 - ABSORPTION) / (floorPath * floorPath));
			const double earlierDb = db(energyBefore(response, floorPath)) - measuredDb;
			const bool ok = std::abs(measuredDb - expectedDb) <= LEVEL_TOLERANCE_DB && earlierDb <= ABSENT_DB;
			std::printf("    [%s] floor reflection at %.3f m: %+.2f dB, 1/r and sqrt(1 - alpha) %+.2f dB; nothing earlier (%.1f dB)\n",
						ok ? "ok" : "FAIL", floorPath, measuredDb, expectedDb, earlierDb);
			return ok;
		}

		// A floor that absorbs everything reflects nothing; the ceiling still does, 2 (H - h) above.
		bool checkAbsorbingFloor(const instrument::RoomGeometry &geometry)
		{
			const double floorPath = std::hypot(DISTANCE, 2.0 * instrument::ROOM_EAR_HEIGHT);
			const double ceilingPath = std::hypot(DISTANCE, 2.0 * (geometry.height() - instrument::ROOM_EAR_HEIGHT));
			const auto response = impulseResponse(room(ABSORPTION, 1.0, ABSORPTION, 0.0));
			const double ceilingDb = db(energyAround(response.left, ceilingPath) + energyAround(response.right, ceilingPath));
			const double floorDb = db(energyAround(response.left, floorPath) + energyAround(response.right, floorPath)) - ceilingDb;
			const double expectedCeilingDb = db((1.0 - ABSORPTION) / (ceilingPath * ceilingPath));
			const bool ok = floorDb <= ABSENT_DB && std::abs(ceilingDb - expectedCeilingDb) <= LEVEL_TOLERANCE_DB;
			std::printf("    [%s] absorbing floor: floor reflection %.1f dB below the ceiling's (%+.2f dB, expected %+.2f dB)\n",
						ok ? "ok" : "FAIL", -floorDb, ceilingDb, expectedCeilingDb);
			return ok;
		}

		// A source hard right: the right wall's reflection comes from the right, the left wall's from the left.
		bool checkSideWalls(const instrument::RoomGeometry &geometry)
		{
			const auto source = geometry.source(DISTANCE, instrument::DirectPathDesign::azimuth(1.0));
			const double head = geometry.listener().x;
			const double rightPath = 2.0 * geometry.width() - source.x - head;
			const double leftPath = source.x + head;
			const auto response = impulseResponse(room(ABSORPTION, ABSORPTION, ABSORPTION, 1.0));
			const double rightWallDb = db(energyAround(response.left, rightPath)) - db(energyAround(response.right, rightPath));
			const double leftWallDb = db(energyAround(response.right, leftPath)) - db(energyAround(response.left, leftPath));
			const bool ok = rightWallDb <= SIDE_SEPARATION_DB && leftWallDb <= SIDE_SEPARATION_DB;
			std::printf("    [%s] source hard right: right wall's reflection %.1f dB on the left, left wall's %.1f dB on the right\n",
						ok ? "ok" : "FAIL", rightWallDb, leftWallDb);
			return ok;
		}

		// The network's feed loses what the diffuse field has lost over the image sources' time, 2 mean free paths.
		bool checkLateFeed(const instrument::RoomGeometry &geometry)
		{
			instrument::BandAbsorption alpha;
			std::fill(std::begin(alpha), std::end(alpha), ABSORPTION);
			const instrument::RoomAcoustics acoustics(geometry, alpha);
			instrument::LineLoss feed;
			instrument::RoomLossDesign::designLateFeed(acoustics, DEFAULT_SAMPLE_RATE, feed);
			bool ok = true;
			const double earlySeconds = instrument::ROOM_REFLECTION_ORDER * geometry.meanFreePath() / instrument::SPEED_OF_SOUND;
			for (int band = 0; band < instrument::ROOM_BANDS; ++band)
			{
				const double f = instrument::ROOM_BAND_CENTRES_HZ[band];
				const double measuredDb = instrument::DB_PER_AMPLITUDE_DECADE * std::log10(feed.gain) +
										  instrument::AbsorptionFilter::responseDb(feed.pole, feed.eq, f, DEFAULT_SAMPLE_RATE);
				const double expectedDb = -DECAY_DB * earlySeconds / acoustics.reverbTime(f);
				const bool passed = std::abs(measuredDb - expectedDb) <= FEED_TOLERANCE_DB;
				ok &= passed;
				std::printf("    [%s] late feed at %5.0f Hz: %+.2f dB, decay over %.1f ms %+.2f dB\n", passed ? "ok" : "FAIL", f, measuredDb,
							1000.0 * earlySeconds, expectedDb);
			}
			return ok;
		}
	}

	bool EarlyReflectionsTest::run()
	{
		const instrument::RoomGeometry geometry(ROOM_SIZE);
		bool ok = checkFloorReflection();
		ok &= checkAbsorbingFloor(geometry);
		ok &= checkSideWalls(geometry);
		ok &= checkLateFeed(geometry);
		return ok;
	}
}
