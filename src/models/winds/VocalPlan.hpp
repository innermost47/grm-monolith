// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/winds/VocalConstants.hpp"

namespace instrument
{
	struct VocalPlan
	{
		vocal::Style style = vocal::Choir;
		vocal::Throat throat = vocal::ClearThroat;
		double weight = 1.0; // per singer, for incoherent power addition
		double leak = 0.0; // m^2, left open behind a man's folds
		double folds = 1.0; // their size, over the singer's own
		double fade = vocal::USUAL_FADE; // s, for the voice to die away
	};
}
