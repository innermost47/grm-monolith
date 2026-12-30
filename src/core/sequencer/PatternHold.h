// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// What a hand is at work on, what a menu or a question is about, stays in sight until it is over, whatever pattern starts
	// meanwhile: each track goes on showing the one it shows now, for as long as this lives. On the thread of the interface.
	class PatternHold
	{
	public:
		static constexpr int EVERY_TRACK = -1;
		explicit PatternHold(const SequencerData &data, int track = EVERY_TRACK);
		~PatternHold();
		PatternHold(const PatternHold &) = delete;
		PatternHold &operator=(const PatternHold &) = delete;

	private:
		template <class Act> void each(Act act);

		const std::shared_ptr<SequencerData::Hands> held;
		const int only;
	};
}
