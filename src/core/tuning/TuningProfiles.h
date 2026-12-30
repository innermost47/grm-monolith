// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/tuning/TuningProfile.hpp"

namespace instrument
{
	// The scales that come with the plugin. Their intervals and where they were read: docs/TUNINGS.md.
	class TuningProfiles
	{
	public:
		static const std::vector<TuningProfile> &all();
	};
}
