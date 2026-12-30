// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// A step's values at one moment, outside the shared state (a copied scene).
	struct StepValues
	{
		bool gate = false;
		bool slide = false;
		float velocity = 0.0f;
		int note = 0;
		float strikeZone = -1.0f;
		float hardness = -1.0f;
		bool hold = false;
		std::array<float, SEQ_CURVES> curves{SEQ_CURVE_DEFAULT, SEQ_CURVE_DEFAULT, SEQ_CURVE_DEFAULT};
		bool operator==(const StepValues &other) const
		{
			return hold == other.hold && gate == other.gate && slide == other.slide && velocity == other.velocity &&
				note == other.note && strikeZone == other.strikeZone && hardness == other.hardness && curves == other.curves;
		}
	};
}
