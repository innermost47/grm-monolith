// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// A blank pattern opens in the roll of the one its track comes from: a drone stays a drone from one pattern to the next, and
	// from scene to scene. The roll is lent: nothing is written there until a hand writes, or chooses. On the thread of the interface.
	class RollLender
	{
	public:
		explicit RollLender(SequencerData &sequencer) : data(sequencer) {}
		void follow();
		// What is shown now is as it must be: another session, an undo. Any thread.
		void forget() { forgotten.store(true); }

	private:
		SequencerData &data;
		std::array<PatternId, SEQ_TRACKS> seen{};
		std::atomic<bool> forgotten{false};
	};
}
