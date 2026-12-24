// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/ModuleGeom.hpp"
#include "models/StringSet.hpp"

namespace instrument
{
	// What the strings of a module are, from its settings, whoever reads them.
	struct ModuleStrings
	{
		static bool present(int soundingBody, bool followsNotes) { return soundingBody == GEOM_STRING && followsNotes; }
		static bool isTanpura(bool present, int set) { return present && set == Tanpura; }
	};
}
