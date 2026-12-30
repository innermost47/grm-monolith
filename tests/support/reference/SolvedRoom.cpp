// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/reference/SolvedRoom.h"
#include <algorithm>
#include <iterator>
#include "core/room/DirectPathDesign.h"
#include "core/room/EarlyReflectionDesign.h"
#include "core/room/absorption/RoomAbsorption.h"
#include "core/room/RoomAcoustics.h"
#include "core/room/RoomGeometry.h"
#include "core/room/RoomNetworkDesign.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	instrument::RoomConfig SolvedRoom::make(double size, double absorption, double distance)
	{
		instrument::RoomAbsorption::SurfaceAbsorption surfaces;
		for (auto &bands : surfaces)
			std::fill(std::begin(bands), std::end(bands), absorption);
		return make(size, surfaces, distance, 0.0);
	}

	instrument::RoomConfig SolvedRoom::make(double size, const instrument::RoomAbsorption::SurfaceAbsorption &surfaces, double distance, double pan)
	{
		const instrument::RoomGeometry geometry(size);
		instrument::BandAbsorption mean;
		instrument::RoomAbsorption::mean(geometry, surfaces, mean);
		const instrument::RoomAcoustics acoustics(geometry, mean);
		instrument::RoomConfig room;
		instrument::RoomNetworkDesign::design(acoustics, DEFAULT_SAMPLE_RATE, room);
		instrument::EarlyReflectionDesign::designSurfaces(acoustics, surfaces, DEFAULT_SAMPLE_RATE, room);
		instrument::RoomStands stands;
		stands.at.fill({pan, distance});
		instrument::DirectPathDesign::design(geometry, stands, DEFAULT_SAMPLE_RATE, room);
		instrument::EarlyReflectionDesign::designImages(geometry, stands, DEFAULT_SAMPLE_RATE, room);
		return room;
	}

	instrument::RoomConfig SolvedRoom::withoutDirect(instrument::RoomConfig config)
	{
		std::fill(std::begin(config.direct_gain), std::end(config.direct_gain), 0.0);
		return config;
	}

	instrument::RoomConfig SolvedRoom::earlyOnly(instrument::RoomConfig config)
	{
		config.wet = 0.0;
		return withoutDirect(config);
	}

	instrument::RoomConfig SolvedRoom::lateOnly(instrument::RoomConfig config)
	{
		withoutReflections(config);
		return withoutDirect(config);
	}

	instrument::RoomConfig SolvedRoom::directOnly(instrument::RoomConfig config)
	{
		config.wet = 0.0;
		withoutReflections(config);
		return config;
	}

	void SolvedRoom::withoutReflections(instrument::RoomConfig &config)
	{
		for (auto &loss : config.surface_loss)
			loss.gain = 0.0;
	}

	instrument::SpotSignals SolvedRoom::firstModule(double left, double right)
	{
		instrument::SpotSignals signals;
		signals.source[0] = (left + right) / instrument::SQRT2;
		signals.left[0] = left;
		signals.right[0] = right;
		return signals;
	}
}
