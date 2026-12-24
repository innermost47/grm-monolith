// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/Temperament.hpp"
#include "models/BodyModuleParams.hpp"
#include "models/NoteMap.hpp"
#include "models/Settings.hpp"

namespace instrument
{
	class TarabSolver
	{
	public:
		static void apply(const Settings &settings, const std::string &prefix, const BodyModuleParams &params, NoteMap &map,
						  const Temperament &temperament = {});
		// The one that sounds this note beside the strings of `set`, tuned at its pegs.
		static const SteelWire &wire(StringSet set, int midiNote);
	};
}
