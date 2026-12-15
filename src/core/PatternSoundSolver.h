// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "core/RoomDesignCache.h"
#include "core/TripleBuffer.hpp"
#include "models/PatternModel.hpp"
#include "models/SequencerData.h"
#include "models/Settings.hpp"

namespace instrument
{
	// The patterns' MIDI mode, on the solver's thread: solves the sound of the pattern a held key asks for
	// (SequencerData::requestedSound) before its next step, and publishes it for PatternSoundSwitch.
	class PatternSoundSolver
	{
	public:
		PatternSoundSolver(const SequencerData &data, TripleBuffer<PatternModel> &output);

		// Solves the requested sound when it, its version or the sample rate changed since the last call;
		// returns true when a model was published.
		bool update(double sampleRate, RoomDesignCache *roomCache);

	private:
		const SequencerData &data;
		TripleBuffer<PatternModel> &output;
		Settings settings;
		int solvedPattern = -1;
		std::uint32_t solvedVersion = 0;
		double solvedRate = 0.0;
	};
}
