// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <utility>
#include "models/sequencer/SequencerData.h"
#include "models/sequencer/StepClip.hpp"

namespace instrument
{
	// The steps of a track in the edited scene, a stretch at a time: [from, to). Interface thread.
	class StepEdit
	{
	public:
		using Stretch = std::pair<int, int>;
		static StepClip copy(const SequencerData &data, int track, Stretch stretch);
		// Over what is there, the track made longer when it has to; what stands beyond its longest is left out. Returns what was written.
		// A curve goes to the one of this track that moves the same knob.
		static Stretch paste(SequencerData &data, int track, int at, const StepClip &clip);
		static void silence(SequencerData &data, int track, Stretch stretch); // the notes go, what a step is set to stays
		static bool written(const SequencerData &data, int track, Stretch stretch); // whether one of them sounds
	};
}
