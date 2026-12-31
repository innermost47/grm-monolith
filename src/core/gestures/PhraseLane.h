// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "models/rolls/PhraseLanes.hpp"

namespace instrument
{
	// How the curves of a phrase are called in a session: as the knob they move, without its module.
	class PhraseLane
	{
	public:
		static constexpr const char *BREATH = "breath"; // no knob: what is blown into a breath controller
		static std::string id(int lane);
	};
}
