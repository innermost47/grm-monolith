// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/bodies/NoteMap.hpp"

namespace instrument
{
	class StringBridgeSolver
	{
	public:
		static void apply(const BodyModuleParams &params, NoteMap &map);
		static const Soundboard &guitar();
		static JawariProfile jawari(double curve = 1.0, int thread = 0);
	};
}
