// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/HeardStep.hpp"
#include "models/SequencerData.h"

namespace instrument
{
	// The pattern a track shows, its steps or its phrase, as another one hears it over its own grid. A shorter one comes round again.
	class HeardSteps
	{
	public:
		static std::vector<HeardStep> of(const SequencerData &data, int track, const SequencerGrid &grid);
	};
}
