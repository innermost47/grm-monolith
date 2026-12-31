// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/BodyModuleParams.hpp"
#include "models/drones/DronePlay.hpp"
#include "models/bodies/CouplingMatrix.hpp"
#include "models/feel/FeelManner.hpp"
#include "models/gestures/GesturePlan.hpp"
#include "models/scenes/Lineup.hpp"
#include "models/bodies/NoteMap.hpp"
#include "models/room/RoomConfig.hpp"
#include "models/room/RoomKeyMap.hpp"
#include "models/modules/SeatPlan.hpp"
#include "models/tuning/Temperament.hpp"

namespace instrument
{
	struct Model
	{
		BodyModuleParams modules[NUM_MODULES];
		NoteMap noteMaps[NUM_MODULES]; // the body each module plays on every note (keytracked modules only)
		unsigned strings = 0; // the modules (one bit each) that have a solved struck string for every key
		Temperament temperaments[NUM_MODULES]; // the scale each module plays
		DronePlay drones[NUM_MODULES];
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
