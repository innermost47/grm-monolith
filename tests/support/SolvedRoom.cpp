// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/SolvedRoom.h"
#include <algorithm>
#include <iterator>
#include "core/DirectPathDesign.h"
#include "core/EarlyReflectionDesign.h"
#include "core/RoomAbsorption.h"
#include "core/RoomAcoustics.h"
#include "core/RoomGeometry.h"
#include "core/RoomNetworkDesign.h"
#include "support/TestConstants.hpp"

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
		double distances[instrument::NUM_MODULES], pans[instrument::NUM_MODULES];
		std::fill(std::begin(distances), std::end(distances), distance);
		std::fill(std::begin(pans), std::end(pans), pan);
		instrument::DirectPathDesign::design(geometry, distances, pans, DEFAULT_SAMPLE_RATE, room);
		instrument::EarlyReflectionDesign::designImages(geometry, distances, pans, DEFAULT_SAMPLE_RATE, room);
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

	instrument::ModuleSignals SolvedRoom::firstModule(double left, double right)
	{
		instrument::ModuleSignals signals;
		signals.source[0] = (left + right) / instrument::SQRT2;
		signals.left[0] = left;
		signals.right[0] = right;
		return signals;
	}
}
