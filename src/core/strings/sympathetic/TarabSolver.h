// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/tuning/Temperament.hpp"
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/NoteMap.hpp"
#include "models/modules/Settings.hpp"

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
