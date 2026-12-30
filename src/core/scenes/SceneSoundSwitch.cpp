// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/scenes/SceneSoundSwitch.h"
#include "core/engine/Engine.h"
#include <chrono>
#include <thread>

namespace instrument
{
	namespace
	{
		constexpr std::chrono::seconds PATIENCE{2}; // far more than a sound takes to be solved
	}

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

	void SceneSoundSwitch::takeNewest()
	{
		if (const auto *newest = solved.consume())
			latest = newest;
	}

	void SceneSoundSwitch::beginBlock(Engine &engine, bool ownSounds, bool patient)
	{
		own = ownSounds;
		waits = patient;
		takeNewest();
		if (waiting >= 0)
		{
			if (!own && data.lineupIn(waiting) == sounding)
				waiting = -1; // the knobs brought it
			else if (isReady(waiting, true))
				apply(waiting, engine);
			return;
		}

		// A saved preset can change the sound of the scene already running. Apply its newly solved version as soon
		// as it is ready; merely selecting another scene never changes this sound.
		if (const int current = data.soundScene.load(); own && current >= 0 && isReady(current, true) && latest->version != appliedVersion)
			apply(current, engine);
	}

	void SceneSoundSwitch::startScene(int scene, Engine &engine)
	{
		waiting = -1;
		if (scene < 0)
			return; // silence keeps the sound
		if (data.requestedSound.load() < 0 && data.knobs.scene.load() == scene)
			return; // nothing launched it, the Live mode was only switched on: it already has the sound of the knobs
		if (!data.sounds.has(scene))
		{
			appliedVersion = 0;
			data.soundScene.store(scene); // no sound of its own: it plays on with the current one
			return;
		}
		// The same scene keeps its sound, unless a newer version of it was saved.
		if (scene != data.soundScene.load() || data.sounds.version(scene) != appliedVersion)
			bring(scene, engine, true);
	}

	void SceneSoundSwitch::turnPatterns(int scene, Engine &engine)
	{
		if (scene < 0 || !data.sounds.has(scene) || data.lineupIn(scene) == sounding || (!own && data.knobs.scene.load() != scene))
			return; // SceneSoundSync brings another scene into the knobs
		if (!own)
			data.requestedSound.store(data.soundScene.load()); // no key asks for anything any more
		bring(scene, engine, false); // it may be one turn of a knob late: the next model makes up for it
	}

	bool SceneSoundSwitch::bring(int scene, Engine &engine, bool latestVersion)
	{
		for (const auto end = std::chrono::steady_clock::now() + PATIENCE; waits && !isReady(scene, true) && std::chrono::steady_clock::now() < end;)
		{
			std::this_thread::sleep_for(std::chrono::milliseconds(1));
			takeNewest();
		}
		if (isReady(scene, latestVersion) && apply(scene, engine))
			return true;
		waiting = scene;
		return false;
	}

	bool SceneSoundSwitch::isReady(int scene, bool latestVersion) const
	{
		return latest != nullptr && latest->scene == scene && latest->lineup == data.lineupIn(scene) && (!latestVersion || latest->version == data.sounds.version(scene));
	}

	bool SceneSoundSwitch::apply(int scene, Engine &engine)
	{
		if (!engine.updateModel(latest->model))
			return false;
		sounding = latest->lineup;
		waiting = -1;
		if (!own)
			return true; // still the sound of the knobs, with the instruments that come in
		// The parameters may still show another scene's sound until SceneSoundSync notices the switch and raises
		// the generation: models solved before that are stale. A refreshed version of the same scene needs no barrier.
		const bool switching = data.soundScene.load() != scene;
		minimumGeneration = data.soundGeneration.load() + (switching ? 1u : 0u);
		appliedVersion = latest->version;
		data.soundScene.store(scene);
		return true;
	}

	bool SceneSoundSwitch::accepts(std::uint32_t generation, int scene, const Lineup &lineup) const
	{
		return generation >= minimumGeneration && (scene < 0 || lineup == data.lineupIn(scene));
	}

	bool SceneSoundSwitch::take(const Model &model, Engine &engine)
	{
		if (!accepts(model.generation, model.scene, model.lineup) || !engine.updateModel(model))
			return false;
		sounding = model.lineup;
		return true;
	}

	void SceneSoundSwitch::take(const MixLevels &faders, Engine &engine)
	{
		if (accepts(faders.generation, faders.scene, faders.lineup))
			engine.setLevels(faders);
	}
}
