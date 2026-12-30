// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "core/engine/Engine.h"
#include "core/engine/TripleBuffer.hpp"
#include "models/scenes/Lineup.hpp"
#include "models/mix/MixLevels.hpp"
#include "models/modules/Model.hpp"
#include "models/scenes/SceneModel.hpp"
#include "models/sequencer/SequencerData.h"

namespace instrument
{
	// On the audio thread, whose sound the engine has: that of the knobs, or one solved ahead by SceneSoundSolver, a scene
	// that a key or the Live mode starts, the instrument of a pattern that comes in. Each is there before its first note; one that is
	// not solved in time comes as soon as it is, the music never waits. Never allocates.
	class SceneSoundSwitch
	{
	public:
		SceneSoundSwitch(SequencerData &data, TripleBuffer<SceneModel> &solved);

		void reset();
		// A held key asks for its scene's sound (-1: none): it is solved from now on.
		void request(int scene);
		// At each block's start: takes the newest solved sound, and applies a late one. `ownSounds`: the scenes play with their own sound,
		// not with that of the knobs. `patient`: nobody listens, a file is written; the solver is waited for.
		void beginBlock(Engine &engine, bool ownSounds, bool patient = false);
		// At the scene's first step (-1: none).
		void startScene(int scene, Engine &engine);
		// At a bar, once the tracks have gone to their next pattern.
		void turnPatterns(int scene, Engine &engine);
		// What was solved from the knobs, unless it is no longer what is heard: read before the last scene's sound was written into
		// them, or with the instrument of a pattern that is over.
		bool take(const Model &solvedFromKnobs, Engine &engine);
		void take(const MixLevels &faders, Engine &engine);
		void holds(const Lineup &lineup) { sounding = lineup; } // the engine was given it by hand

	private:
		bool accepts(std::uint32_t generation, int scene, const Lineup &lineup) const;
		bool isReady(int scene, bool latestVersion) const;
		bool apply(int scene, Engine &engine);
		bool bring(int scene, Engine &engine, bool latestVersion); // or it is waited for
		void takeNewest();

		SequencerData &data;
		TripleBuffer<SceneModel> &solved;
		const SceneModel *latest = nullptr;
		int waiting = -1; // a scene whose sound is not solved yet
		bool own = false, waits = false;
		std::uint32_t minimumGeneration = 0;
		std::uint32_t appliedVersion = 0;
		Lineup sounding; // the instruments that the engine has
	};
}
