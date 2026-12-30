// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// The patterns that a throw of the dice draws: those it is asked for, and the tracks that follow them. A track follows the one it
	// listens to when it is told to (DrawRules) and the two patterns play together: the same scene, the same number, heard now or, at
	// rest, starting together. Each track is drawn once, after the one it listens to.
	class DrawPlan
	{
	public:
		using Order = std::vector<PatternId>;
		DrawPlan(const SequencerData &sequencer, const Order &asked, const std::function<bool(PatternId)> &canDraw);

		const Order &order() const { return all; }
		PatternId heardOn(int track) const; // what those that listen to this track hear: what was just drawn there, or what it shows

	private:
		void place(PatternId id, const Order &found);

		const SequencerData &data;
		Order all;
		std::array<bool, SEQ_TRACKS> placed{};
	};
}
