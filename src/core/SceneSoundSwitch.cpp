// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SceneSoundSwitch.h"

namespace instrument
{
	SceneSoundSwitch::SceneSoundSwitch(SequencerData &sequencer, TripleBuffer<SceneModel> &solvedSounds)
		: data(sequencer), solved(solvedSounds) {}

	void SceneSoundSwitch::reset()
	{
		waiting = -1;
		appliedVersion = 0;
		data.requestedSound.store(-1);
		data.soundScene.store(-1);
	}

	void SceneSoundSwitch::request(int scene)
	{
		data.requestedSound.store(scene);
	}

	void SceneSoundSwitch::beginBlock(Engine &engine)
	{
		if (const auto *newest = solved.consume())
			latest = newest;
		if (waiting >= 0)
		{
			apply(waiting, engine);
			return;
		}

		// A saved preset can change the sound of the scene already running. Apply its newly solved version as soon
		// as it is ready; merely selecting another scene never changes this sound.
		const int current = data.soundScene.load();
		if (current >= 0 && latest != nullptr && latest->scene == current &&
			latest->version == data.sounds.version(current) && latest->version != appliedVersion)
			apply(current, engine);
	}

	void SceneSoundSwitch::startScene(int scene, Engine &engine)
	{
		waiting = -1;
		if (scene < 0)
			return; // silence keeps the sound
		if (scene == data.soundScene.load())
		{
			if (data.sounds.has(scene) && data.sounds.version(scene) != appliedVersion && !apply(scene, engine))
				waiting = scene;
			return; // the same scene keeps its sound, including a newly saved version of it
		}
		if (!data.sounds.has(scene))
		{
			appliedVersion = 0;
			data.soundScene.store(scene); // no sound of its own: it plays on with the current one
			return;
		}
		if (!apply(scene, engine))
			waiting = scene;
	}

	bool SceneSoundSwitch::apply(int scene, Engine &engine)
	{
		if (latest == nullptr || latest->scene != scene || latest->version != data.sounds.version(scene) ||
			!engine.updateModel(latest->model))
			return false;
		// The parameters may still show another scene's sound until SceneSoundSync notices the switch and raises
		// the generation: models solved before that are stale. A refreshed version of the same scene needs no barrier.
		const int current = data.soundScene.load();
		const bool switching = current != scene;
		minimumGeneration = data.soundGeneration.load() + (switching ? 1u : 0u);
		appliedVersion = latest->version;
		data.soundScene.store(scene);
		waiting = -1;
		return true;
	}
}
