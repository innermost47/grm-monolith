// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/HeldInstrument.hpp"

namespace instrument
{
	// What the player of a module holds, for its body, what excites it, and the instrument it is.
	class PlayerInstrument
	{
	public:
		// `choice`: the value of the parameter ModuleInstrument names, 0 when there is none.
		static ui::HeldInstrument of(int geom, int exciter, int choice);
	};
}
