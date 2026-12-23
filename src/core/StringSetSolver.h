// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/BodyModuleParams.hpp"
#include "models/NoteMap.hpp"
#include "models/OpenString.hpp"
#include "models/StringSet.hpp"
#include "models/WireLoss.hpp"

namespace instrument
{
	class StringSetSolver
	{
	public:
		// Course indices start at zero on the bass side. The host selector
		// reserves zero for automatic assignment.
		static int count(StringSet set);
		static OpenString wire(StringSet set, int index);
		// What it loses by itself at its open tension, unknown unless it is a bare metal wire of known gauge.
		static const WireLoss &loss(StringSet set, int index);
		static int select(StringSet set, double hz, int preference);
		static void solve(const BodyModuleParams &params, NoteMap &map);
	};
}
