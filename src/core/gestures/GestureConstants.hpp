// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

// What a gesture moves, as its parameters hold it.
namespace instrument::gestures
{
	constexpr int ROUTES = 4; // what one gesture can move at once
	// After the prefix of the gesture. The first route keeps the id it had when a gesture moved a single knob.
	constexpr const char *TARGET_ID = "lfo_target", *MODULE_ID = "lfo_to", *AMOUNT_ID = "lfo_amount";
	inline std::string routeId(const char *base, int route) { return route == 0 ? std::string(base) : base + std::to_string(route + 1); }

	// Whose knob it is: the module that makes the gesture, else one by its place. A sound that goes to another module keeps moving itself.
	constexpr int OWN = 0;
	constexpr int moduleOf(int choice, int own) { return choice == OWN ? own : choice - 1; }
	constexpr int choiceOf(int module, int own) { return module == own ? OWN : module + 1; }
}
