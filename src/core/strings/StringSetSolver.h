// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/NoteMap.hpp"
#include "models/strings/OpenString.hpp"
#include "models/strings/StringSet.hpp"
#include "models/piano/WireLoss.hpp"

namespace instrument
{
	class StringSetSolver
	{
	public:
		// Course indices start at zero on the bass side. The host selector
		// reserves zero for automatic assignment.
		static int count(StringSet set);
		static OpenString wire(StringSet set, int index);
		// The same strings in another matter, a string maker's way: at the pitch and the tension the instrument is built for, so as
		// heavy as they were, and the thicker the lighter their matter is.
		static OpenString wire(StringSet set, int index, int matter);
		static int openKey(StringSet set, int index);
		// What it loses by itself at its open tension, unknown unless it is a bare metal wire of known gauge.
		static const WireLoss &loss(StringSet set, int index);
		static int select(StringSet set, double hz, int preference);
		static void solve(const BodyModuleParams &params, NoteMap &map);
	};
}
