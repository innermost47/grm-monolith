// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/modules/ModuleInstruments.hpp"
#include "models/sequencer/PatternId.hpp"

namespace instrument
{
	// The instrument that a copied pattern takes with it, and where it comes from. Another track keeps its own.
	struct PatternInstrument
	{
		PatternId from;
		int number = 0;
		ModulePart part;
	};
}
