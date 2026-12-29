// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "core/CoreConstants.hpp"
#include "models/BodyModuleParams.hpp"
#include "models/CouplingMatrix.hpp"
#include "models/FeelManner.hpp"
#include "models/GesturePlan.hpp"
#include "models/Lineup.hpp"
#include "models/NoteMap.hpp"
#include "models/RoomConfig.hpp"
#include "models/RoomKeyMap.hpp"
#include "models/SeatPlan.hpp"
#include "models/Temperament.hpp"

namespace instrument
{
	struct Model
	{
		BodyModuleParams modules[NUM_MODULES];
		NoteMap noteMaps[NUM_MODULES]; // the body each module plays on every note (keytracked modules only)
		unsigned strings = 0; // the modules (one bit each) that have a solved struck string for every key
		Temperament temperaments[NUM_MODULES]; // the scale each module plays
		CouplingMatrix coupling;
		GesturePlan gestures; // of every module, solved together
		RoomConfig room;
		RoomKeyMap roomKeys;
		double masterLevel = 0.0;
		double masterAutoGain = 1.0;
		int tanpuraSamples[NUM_MODULES][AUTO_WIRES]{}; // from one string to the next, of each that plays by itself
		float tanpuraTouch[NUM_MODULES][AUTO_WIRES]{}; // how hard each is plucked
		double solvedSampleRate = 0.0;
		// SequencerData::soundGeneration when the parameters were read: a model older than the last scene sound
		// written into them is stale (SceneSoundSwitch).
		std::uint32_t generation = 0;
		std::uint32_t rank = 0; // MixLevels::rank
		int scene = -1;			// whose sound it is, and the instruments of its patterns
		Lineup lineup;
		FeelManner feel; // how the accompanists answer
		std::array<SeatPlan, place::COUNT - NUM_MODULES> seats; // who holds the places after the modules
		const SeatPlan &seat(int place) const { return seats[static_cast<std::size_t>(place - NUM_MODULES)]; }
		const PlaceParams &place(int place) const { return place::isModule(place) ? modules[place] : seat(place).place; }
	};
}
