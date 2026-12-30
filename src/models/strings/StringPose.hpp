// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/strings/LaidString.hpp"

namespace ui
{
	// A string as it is drawn: how it lies on its instrument, and how much it moves now.
	struct StringPose
	{
		instrument::LaidString laid;
		float reach = 1.0f;	   // its length, as a share of the longest that is played
		float gauge = 1.0f;	   // its diameter, those that are played being 1 on average
		float pace = 1.0f;	   // how fast it moves against the lowest one, slowed down for the eye
		float energy = 0.0f;   // 0 still, 1 a strong stroke
		float speaking = 1.0f; // the share of its length that moves, from its bridge to the finger

		bool there() const { return laid.length > 0.0; }
	};
}
