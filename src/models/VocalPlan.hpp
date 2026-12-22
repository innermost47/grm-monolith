// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/VocalConstants.hpp"

namespace instrument
{
	struct VocalPlan
	{
		vocal::Style style = vocal::Choir;
		vocal::Throat throat = vocal::ClearThroat;
		double weight = 1.0; // per singer, for incoherent power addition
		double noise = 0.0; // uniform noise coefficient before pulse-shape correction
		double formantSpacing = 0.0; // F3 / F2 when both formants focus one harmonic
		double focusDecay = 0.0;
	};
}
