// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include "core/CoreConstants.hpp"
#include "models/Phrase.hpp"
#include "models/StepValues.hpp"

namespace instrument
{
	// A pattern of a track copied out of the shared state: what a clipboard and an undo hold.
	struct PatternSnapshot
	{
		int bars = 1;
		std::array<StepValues, SEQ_CAPACITY> steps;
		std::array<int, SEQ_CURVES> curveTargets{};
		std::shared_ptr<const Phrase> phrase;

		using Shared = std::shared_ptr<const PatternSnapshot>; // nullptr: nothing was written there

		bool operator==(const PatternSnapshot &other) const
		{
			return bars == other.bars && steps == other.steps && curveTargets == other.curveTargets &&
				   (phrase == other.phrase || (phrase && other.phrase && *phrase == *other.phrase));
		}
		static bool same(const Shared &a, const Shared &b) { return a == b || (a && b && *a == *b); }
	};
}
