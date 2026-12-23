// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/PatternState.hpp"
#include "models/Phrase.hpp"
#include "models/RollKind.hpp"
#include "models/SequencerGrid.hpp"

namespace instrument
{
	// A track goes from its steps to notes or to a line, and back. What it wrote each way is found again.
	class RollSwitch
	{
	public:
		static RollKind of(const Phrase *phrase) { return phrase == nullptr || !phrase->enabled ? RollKind::Steps : phrase->drone ? RollKind::Drone : RollKind::Piano; }
		// `current`: nullptr when the track only ever had steps, which are rewritten when notes come back to them.
		static Phrase to(RollKind kind, const Phrase *current, PatternState::TrackSteps &steps, const SequencerGrid &grid, int emptyNote);

	private:
		static void leave(Phrase &phrase, PatternState::TrackSteps &steps, const SequencerGrid &grid);
		static void play(Phrase &phrase, const PatternState::TrackSteps &steps, const SequencerGrid &grid, bool drone, int emptyNote);
	};
}
