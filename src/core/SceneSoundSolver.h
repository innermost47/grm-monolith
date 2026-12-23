// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "core/RoomDesignCache.h"
#include "core/TripleBuffer.hpp"
#include "models/SceneModel.hpp"
#include "models/SequencerData.h"
#include "models/Settings.hpp"

namespace instrument
{
	// The scenes' MIDI mode, on the solver's thread: solves the sound of the scene a held key asks for
	// (SequencerData::requestedSound) before its next step, and publishes it for SceneSoundSwitch.
	class SceneSoundSolver
	{
	public:
		SceneSoundSolver(const SequencerData &data, TripleBuffer<SceneModel> &output);

		// Solves the requested sound when it, its version or the sample rate changed since the last call;
		// returns true when a model was published.
		bool update(double sampleRate, RoomDesignCache *roomCache);

	private:
		const SequencerData &data;
		TripleBuffer<SceneModel> &output;
		Settings settings;
		int solvedScene = -1;
		std::uint32_t solvedVersion = 0;
		double solvedRate = 0.0;
	};
}
