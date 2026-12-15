// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "core/Engine.h"
#include "core/TripleBuffer.hpp"
#include "models/Model.hpp"
#include "models/PatternModel.hpp"
#include "models/SequencerData.h"

namespace instrument
{
	// The patterns' MIDI mode, on the audio thread: a pattern starting at a bar line brings its own sound, solved
	// ahead by PatternSoundSolver, before its first note. A sound not solved in time (a key pressed just before the
	// bar) is applied as soon as it is: the pattern always starts on time. Never allocates.
	class PatternSoundSwitch
	{
	public:
		PatternSoundSwitch(SequencerData &data, TripleBuffer<PatternModel> &solved);

		void reset();
		// A held key asks for its pattern's sound (-1: none): it is solved from now on.
		void request(int pattern);
		// At each block's start: takes the newest solved sound, and applies a late one.
		void beginBlock(Engine &engine);
		// At the bar line where `pattern` starts (-1: none).
		void startPattern(int pattern, Engine &engine);
		// Whether a model solved from the parameters is current: those read before the last pattern sound was
		// written into them would bring the previous pattern's sound back.
		bool accepts(const Model &model) const { return model.generation >= minimumGeneration; }

	private:
		bool apply(int pattern, Engine &engine);

		SequencerData &data;
		TripleBuffer<PatternModel> &solved;
		const PatternModel *latest = nullptr;
		int waiting = -1; // a started pattern whose sound is not solved yet
		std::uint32_t minimumGeneration = 0;
		std::uint32_t appliedVersion = 0;
	};
}
