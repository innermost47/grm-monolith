// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/Temperament.hpp"
#include "models/NoteMap.hpp"

namespace instrument
{
	class ChikariSolver
	{
	public:
		static void apply(NoteMap &map, int raga, int tonic, bool enabled = false, bool includePa = true,
						  const Temperament &temperament = {});
	};
}
