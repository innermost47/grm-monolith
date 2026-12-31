// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/TrackPattern.hpp"
#include "models/rolls/Phrase.hpp"
#include "models/rolls/RollKind.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// A track goes from its steps to notes or to a line, and back. What it wrote each way is found again.
	class RollSwitch
	{
	public:
		static RollKind of(const Phrase *phrase) { return phrase == nullptr || !phrase->enabled ? RollKind::Steps : phrase->paint ? RollKind::Paint : phrase->drone ? RollKind::Drone : phrase->flute ? RollKind::Flute : phrase->voice ? RollKind::Voice : RollKind::Piano; }
		// `current`: nullptr when the track only ever had steps, which are rewritten when notes come back to them.
		static Phrase to(RollKind kind, const Phrase *current, TrackPattern::Steps &steps, const SequencerGrid &grid);
		static Phrase blank(RollKind kind, const SequencerGrid &grid);

	private:
		static void leave(Phrase &phrase, TrackPattern::Steps &steps, const SequencerGrid &grid);
		static void play(Phrase &phrase, const TrackPattern::Steps &steps, const SequencerGrid &grid, RollKind kind);
	};
}
