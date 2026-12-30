// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/tuning/Temperament.hpp"
#include "models/bodies/NoteMap.hpp"

namespace instrument
{
	class ChikariSolver
	{
	public:
		static void apply(NoteMap &map, int raga, int tonic, bool enabled = false, bool includePa = true,
						  const Temperament &temperament = {});
		// A raga without Pa leaves the string of the lower Pa out.
		static bool hasPancham(int raga, bool includePa);
		static double length(StringSet set, int wire); // m, from the bridge to its pin, wherever it is tuned
	};
}
