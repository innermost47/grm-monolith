// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "core/Engine.h"
#include "core/TripleBuffer.hpp"
#include "models/Model.hpp"
#include "models/SceneModel.hpp"
#include "models/SequencerData.h"

namespace instrument
{
	// The scenes' MIDI mode, on the audio thread: a scene brings its own sound, solved ahead by
	// SceneSoundSolver, before its first note. A sound not solved in time is applied as soon as it is: the scene
	// always starts on time. Never allocates.
	class SceneSoundSwitch
	{
	public:
		SceneSoundSwitch(SequencerData &data, TripleBuffer<SceneModel> &solved);

		void reset();
		// A held key asks for its scene's sound (-1: none): it is solved from now on.
		void request(int scene);
		// At each block's start: takes the newest solved sound, and applies a late one.
		void beginBlock(Engine &engine);
		// At the scene's first step (-1: none).
		void startScene(int scene, Engine &engine);
		// Whether a model solved from the parameters is current: those read before the last scene sound was
		// written into them would bring the previous scene's sound back.
		bool accepts(std::uint32_t generation) const { return generation >= minimumGeneration; }

	private:
		bool apply(int scene, Engine &engine);

		SequencerData &data;
		TripleBuffer<SceneModel> &solved;
		const SceneModel *latest = nullptr;
		int waiting = -1; // a started scene whose sound is not solved yet
		std::uint32_t minimumGeneration = 0;
		std::uint32_t appliedVersion = 0;
	};
}
