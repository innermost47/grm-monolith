// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/RoomDesignCache.h"
#include "models/RoomStands.hpp"
#include "models/Model.hpp"
#include "models/Settings.hpp"

namespace instrument
{
	// Builds the GRM relational network of the instrument from raw parameter values and solves it into an
	// engine model. Each body's own laws (Topology) are the relations; published material properties, with
	// their spread, are the measurements. Runs on the solver thread only (allocates).
	class NetworkSolver
	{
	public:
		// Never throws. Inputs are clamped to their declared ranges first. On success writes a fully finite
		// model into `outModel` and returns true; on failure (non-finite input, solver exception or
		// non-finite result) leaves `outModel` untouched and returns false. A cache kept between solves (the solver
		// thread's) designs the room again only when the room itself has changed; without one, it is designed every
		// time.
		static bool solve(const Settings &settings, double sampleRate, Model &outModel, RoomDesignCache *roomCache = nullptr) noexcept;

		// Which gestures run and what each knob follows, over all the modules.
		static void planGestures(Model &outModel);

	private:
		static void solveInto(const Settings &settings, double sampleRate, RoomDesignCache &roomCache, Model &outModel);
		static void readPlace(const Settings &settings, const std::string &prefix, PlaceParams &place);
		static void readSeats(const Settings &settings, Model &outModel);
		static RoomStands standsOf(const Model &model);
		static void readModuleParameters(const Settings &settings, Model &outModel);
		static void solveBodies(Model &outModel);
		static void solveNoteMaps(const Settings &settings, Model &outModel);
		static void readCoupling(const Settings &settings, Model &outModel);
		static void solveRoom(const Settings &settings, double sampleRate, RoomDesignCache &roomCache, Model &outModel);
		static void solveMasterGain(Model &outModel);
		static bool hasOnlyFiniteValues(const Model &model);
	};
}
