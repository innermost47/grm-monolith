// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/RenderScenario.hpp"

namespace grmtest
{
	// Fixed list of scenarios covering every engine code path (topologies, bodies, exciters,
	// LFO targets and waves, coupling, room, polyphony, live parameter updates, sample rates).
	// The order matters: the engine still holds process-wide random generators.
	class ScenarioCatalog
	{
	public:
		static std::vector<RenderScenario> build();
	};
}
