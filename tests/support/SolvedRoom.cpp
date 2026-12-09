// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/SolvedRoom.h"
#include <algorithm>
#include <iterator>
#include "core/DirectPathDesign.h"
#include "core/RoomAcoustics.h"
#include "core/RoomGeometry.h"
#include "core/RoomNetworkDesign.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	instrument::RoomConfig SolvedRoom::make(double size, double absorption, double distance)
	{
		const instrument::RoomGeometry geometry(size);
		instrument::BandAbsorption bands;
		std::fill(std::begin(bands), std::end(bands), absorption);
		instrument::RoomConfig room;
		instrument::RoomNetworkDesign::design(instrument::RoomAcoustics(geometry, bands), DEFAULT_SAMPLE_RATE, room);
		double distances[instrument::NUM_MODULES], pans[instrument::NUM_MODULES] = {};
		std::fill(std::begin(distances), std::end(distances), distance);
		instrument::DirectPathDesign::design(geometry, distances, pans, DEFAULT_SAMPLE_RATE, room);
		return room;
	}

	instrument::RoomConfig SolvedRoom::withoutDirect(instrument::RoomConfig config)
	{
		std::fill(std::begin(config.direct_gain), std::end(config.direct_gain), 0.0);
		return config;
	}

	instrument::ModuleSignals SolvedRoom::firstModule(double left, double right)
	{
		instrument::ModuleSignals signals;
		signals.left[0] = left;
		signals.right[0] = right;
		return signals;
	}
}
