// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"

namespace grmtest
{
	// Bodies built the way NetworkSolver reads them: knob defaults, the material's published properties.
	class TestBodies
	{
	public:
		static instrument::BodyModuleParams make(int geom, int material, double shape = 0.0);
	};
}
