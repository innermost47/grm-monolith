// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/room/RoomColorationTest.h"
#include <algorithm>
#include <cstdio>
#include <iterator>
#include "core/engine/CoreConstants.hpp"
#include "core/room/RoomAcoustics.h"
#include "core/room/RoomDecayDiffusion.h"
#include "core/room/RoomGeometry.h"
#include "support/reference/SolvedRoom.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool RoomColorationTest::run()
	{
		int capacities[instrument::ROOM_LINES];
		instrument::RoomDecayDiffusion::capacities(DEFAULT_SAMPLE_RATE, capacities);

		bool ok = true;
		for (double size : {instrument::ROOM_SIZE_MIN, 8.0, 20.0, instrument::ROOM_SIZE_MAX})
		{
			for (double absorption : {instrument::ROOM_ABSORPTION_MIN, 0.05, 0.25, instrument::ROOM_ABSORPTION_MAX})
			{
				const auto room = SolvedRoom::make(size, absorption);
				instrument::BandAbsorption bands;
				std::fill(std::begin(bands), std::end(bands), absorption);
				const instrument::RoomAcoustics acoustics(instrument::RoomGeometry(size), bands);
				const double required = instrument::RoomDecayDiffusion::requiredOrder(acoustics, DEFAULT_SAMPLE_RATE);

				double lineOrder = 0.0, order = 0.0;
				bool fits = true;
				for (int i = 0; i < instrument::ROOM_LINES; ++i)
				{
					lineOrder += room.line_lens[i];
					order += room.line_lens[i] + room.decay_lens[i];
					fits &= room.decay_lens[i] <= capacities[i];
				}
				const bool passed = order >= required && fits;
				ok &= passed;
				std::printf("[%s] room %4.0f m, absorption %.2f: order %8.0f for %8.0f required (lines alone %5.2f)%s\n",
							passed ? "PASS" : "FAIL", size, absorption, order, required, lineOrder / required,
							fits ? "" : ", an all-pass exceeds its memory");
			}
		}
		return ok;
	}
}
