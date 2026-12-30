// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace instrument
{
	// What a module knob means for the module's body and exciter: the name it shows (on the knob and as an LFO
	// target), what it acts on (the icon target-<meaning>.svg) and whether turning it is heard at all.
	struct ControlView
	{
		std::string label;
		std::string meaning;
		bool heard = true;
	};
}
