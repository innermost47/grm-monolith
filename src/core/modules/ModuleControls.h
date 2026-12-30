// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/modules/ControlContext.hpp"
#include "models/modules/ControlView.hpp"

namespace instrument
{
	// The single place that says what each module knob means for a body, an exciter and the keytrack: the panel's
	// knobs and the LFO's targets both read it, so a knob and its target always agree. A knob is greyed only where
	// turning it is not heard (measured by the ControlEffect test).
	class ModuleControls
	{
	public:
		// suffix: the knob's id without the module prefix ("force", "pos"…).
		static ControlView view(const std::string &suffix, const ControlContext &context);
		// Every meaning an LFO target can take, on any body and exciter (each has its icon).
		static const std::vector<std::string> &targetMeanings();
	};
}
