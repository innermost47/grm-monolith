// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/ModuleGeom.hpp"
#include "models/strings/StringSet.hpp"

namespace instrument::strings
{
	// What the settings of a module make of its strings, for the engine and the window alike.
	constexpr bool present(int soundingBody, bool followsNotes) { return soundingBody == GEOM_STRING && followsNotes; }
	constexpr bool isTanpura(bool strung, int set) { return strung && set == Tanpura; }
}
