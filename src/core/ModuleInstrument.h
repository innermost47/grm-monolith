// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace instrument
{
	// The choice that names the instrument a module is, for its body and what excites it: a drum, a string set, a flute...
	class ModuleInstrument
	{
	public:
		// The suffix of that parameter, empty when the body is played as it is.
		static std::string suffix(int geom, int exciter, bool keytrack);
	};
}
