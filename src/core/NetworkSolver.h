// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/Model.hpp"
#include "models/Settings.hpp"

namespace instrument
{
	// Builds the GRM relational network from raw parameter values and solves it into an engine model.
	// Runs on the solver thread only (allocates).
	class NetworkSolver
	{
	public:
		static void solve(const Settings &settings, double sampleRate, Model &outModel);

	private:
		static void readModuleParameters(const Settings &settings, Model &outModel);
		static void solveRoom(const Settings &settings, double sampleRate, Model &outModel);
		static void solveMasterGain(Model &outModel);
	};
}
