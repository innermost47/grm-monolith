// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "models/light/SoundLight.hpp"
#include "models/bodies/StrongMode.hpp"

namespace instrument::light
{
	// The modes that a drawing can keep of a body: the strongest, none too close to another, from the lowest up.
	class StrongModes
	{
	public:
		static std::vector<StrongMode> of(const std::array<float, PITCHES> &resting, std::size_t most);
	};
}
