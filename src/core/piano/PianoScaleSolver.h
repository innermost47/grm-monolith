// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/piano/PianoConstants.hpp"
#include "models/piano/PianoString.hpp"

namespace instrument
{
	using PianoScale = std::array<PianoString, piano::KEY_COUNT>;

	class PianoScaleSolver
	{
	public:
		// Solver thread only. Immutable for the lifetime of the plugin.
		static const PianoScale &reference();
	};
}
