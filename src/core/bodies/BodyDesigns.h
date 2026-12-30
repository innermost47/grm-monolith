// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include "models/bodies/BodyDesign.hpp"

namespace instrument
{
	// The body that the knobs of a module describe, read the same way by whoever solves it and by whoever draws it.
	class BodyDesigns
	{
	public:
		using Knobs = std::function<double(const std::string &)>; // the value of one, by its suffix
		static BodyDesign read(const Knobs &value);
		// As its maker usually builds it.
		static BodyDesign usual(int kind);
		// What each knob says for a design, where the listener stands left out.
		static std::vector<std::pair<std::string, double>> knobsOf(const BodyDesign &design);
	};
}
