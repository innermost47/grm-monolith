// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <memory>
#include "core/engine/CoreConstants.hpp"
#include "models/rolls/Phrase.hpp"
#include "models/dice/DrawRules.hpp"
#include "models/sequencer/StepValues.hpp"

namespace instrument
{
	// A pattern of a track copied out of the shared state: what a clipboard and an undo hold.
	struct PatternSnapshot
	{
		int bars = 1;
		std::array<StepValues, SEQ_CAPACITY> steps;
		std::array<int, SEQ_CURVES> curveTargets{};
		std::shared_ptr<const Phrase> phrase;
		bool written = true; // or it is blank, but for the roll it opens in

		DrawRules draw;
		bool lent = false;

		using Shared = std::shared_ptr<const PatternSnapshot>; // nullptr: nothing was written there, no roll was lent

		bool operator==(const PatternSnapshot &other) const
		{
			const auto *mine = told(), *its = other.told();
			return draw == other.draw && bars == other.bars && steps == other.steps && curveTargets == other.curveTargets && (mine == its || (mine != nullptr && its != nullptr && *mine == *its));
		}
		// Whether they say the same music: a roll that is only lent says nothing.
		static bool same(const Shared &a, const Shared &b) { return a == b || (isBlank(a) && isBlank(b)) || (a && b && *a == *b); }

	private:
		static bool isBlank(const Shared &one) { return one == nullptr || !one->written; }
		const Phrase *told() const { return phrase != nullptr && !phrase->lent ? phrase.get() : nullptr; }
	};
}
