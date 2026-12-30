// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/PatternSnapshot.hpp"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// The patterns of a track as the interface handles them: copying one onto another, in any scene. Every step is written
	// atomically, the audio thread may play a pattern while it changes.
	class PatternBank
	{
	public:
		static StepValues read(const StepState &step);
		static void write(const StepValues &values, StepState &step);
		static PatternSnapshot::Shared copy(const SequencerData &data, PatternId id);
		static void paste(SequencerData &data, PatternId id, const PatternSnapshot::Shared &snapshot);
		// The first untouched pattern of the track after this one, going round; none when all are in use.
		static PatternId cloneTarget(const SequencerData &data, PatternId id);
	};
}
