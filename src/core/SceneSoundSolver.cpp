// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SceneSoundSolver.h"
#include "core/NetworkSolver.h"

namespace instrument
{
	SceneSoundSolver::SceneSoundSolver(const SequencerData &sequencer, TripleBuffer<SceneModel> &out)
		: data(sequencer), output(out) {}

	bool SceneSoundSolver::update(double sampleRate, RoomDesignCache *roomCache)
	{
		const int scene = data.requestedSound.load();
		// Read before the sound: a sound changed in between is newer than its tag, and solved again next time.
		const std::uint32_t version = data.sounds.version(scene);
		if (version == 0 || sampleRate <= 0.0)
			return false;
		if (scene == solvedScene && version == solvedVersion && sampleRate == solvedRate)
			return false;

		solvedScene = scene;
		solvedVersion = version;
		solvedRate = sampleRate;
		if (!data.sounds.settingsOf(scene, settings))
			return false;
		auto &slot = output.writeSlot();
		if (!NetworkSolver::solve(settings, sampleRate, slot.model, roomCache))
			return false;
		slot.scene = scene;
		slot.version = version;
		output.publish();
		return true;
	}
}
