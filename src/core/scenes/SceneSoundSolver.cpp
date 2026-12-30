// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/scenes/SceneSoundSolver.h"
#include <utility>
#include "core/bodies/NetworkSolver.h"

namespace instrument
{
	SceneSoundSolver::SceneSoundSolver(const SequencerData &sequencer, TripleBuffer<SceneModel> &out)
		: data(sequencer), output(out) {}

	bool SceneSoundSolver::isAsked() const
	{
		const int asked = data.requestedSound.load();
		return asked >= 0 && asked != data.soundScene.load();
	}

	bool SceneSoundSolver::update(double sampleRate, RoomDesignCache *roomCache)
	{
		const bool asked = isAsked();
		const int playing = data.playingScene.load(), scene = asked || playing < 0 ? data.requestedSound.load() : playing;
		// Read before the sound: a sound changed in between is newer than its tag, and solved again next time.
		const std::uint32_t version = data.sounds.version(scene);
		if (version == 0 || sampleRate <= 0.0)
			return false;

		const Want now{scene, version, data.lineupIn(scene), sampleRate}, next{scene, version, data.sounds.lineup(data.chosenIn(scene)), sampleRate};
		if (!asked)
		{
			// A scene that plays with its own sound hears nothing of the knobs: what is changed in it comes from here. The others
			// only need what they did not have in time, when a pattern was chosen at the last moment.
			const auto before = std::exchange(heard, now);
			const bool changed = scene == data.soundScene.load() ? !(now == before) : now.scene == before.scene && now.lineup != before.lineup;
			if (changed && !(now == published))
				return solve(now, roomCache);
		}
		return (asked || !(next == now)) && !(next == published) && solve(next, roomCache);
	}

	bool SceneSoundSolver::solve(const Want &wanted, RoomDesignCache *roomCache)
	{
		published = wanted; // even when it cannot be solved: it would not be the next time either
		if (!data.sounds.settingsOf(wanted.scene, wanted.lineup, settings))
			return false;
		auto &slot = output.writeSlot();
		if (!NetworkSolver::solve(settings, wanted.rate, slot.model, roomCache))
			return false;
		slot.scene = slot.model.scene = wanted.scene;
		slot.version = wanted.version;
		slot.lineup = slot.model.lineup = wanted.lineup;
		output.publish();
		return true;
	}
}
