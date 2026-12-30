// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "core/modules/PlaceConstants.hpp"
#include "models/scenes/Lineup.hpp"

namespace instrument
{
	// Where the faders stand, when nothing else has moved since a model was solved: the engine follows them without a new one.
	struct MixLevels
	{
		double places[place::COUNT]{};
		double master = 0.0;		  // dB
		std::uint32_t generation = 0; // Model::generation
		std::uint32_t rank = 0;		  // among all the solver sends: what comes before the engine's model is already in it
		int scene = -1;				  // Model::scene, Model::lineup
		Lineup lineup;
	};
}
