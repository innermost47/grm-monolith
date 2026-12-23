// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SceneBank.h"

namespace instrument
{
	std::string SceneBank::name(int scene)
	{
		return std::string(1, static_cast<char>('A' + bankOf(scene))) + std::to_string(slotOf(scene) + 1);
	}

	StepValues SceneBank::read(const StepState &step)
	{
		StepValues values{step.gate.load(), step.slide.load(), step.velocity.load(), step.note.load(), step.strikeZone.load(), step.hardness.load(), step.hold.load()};
		for (size_t c = 0; c < SEQ_CURVES; ++c)
			values.curves[c] = step.curves[c].load();
		return values;
	}

	void SceneBank::write(const StepValues &values, StepState &step)
	{
		step.note.store(values.note);
		step.velocity.store(values.velocity);
		step.slide.store(values.slide);
		step.hold.store(values.hold);
		step.gate.store(values.gate);
		step.strikeZone.store(values.strikeZone);
		step.hardness.store(values.hardness);
		for (size_t c = 0; c < SEQ_CURVES; ++c)
			step.curves[c].store(values.curves[c]);
	}

	SceneSnapshot SceneBank::copy(const SequencerData &data, int scene)
	{
		SceneSnapshot snapshot;
		snapshot.timing = data.scenes[scene].timing.load();
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			for (size_t s = 0; s < SEQ_CAPACITY; ++s)
				snapshot.tracks[static_cast<size_t>(t)][s] = read(data.steps(scene, t)[s]);
			for (size_t c = 0; c < SEQ_CURVES; ++c)
				snapshot.curveTargets[static_cast<size_t>(t)][c] = data.scenes[scene].curveTargets[static_cast<size_t>(t)][c].load();
			snapshot.bars[static_cast<size_t>(t)] = data.scenes[scene].bars[static_cast<size_t>(t)].load();
			snapshot.phrases[static_cast<size_t>(t)] = data.phrases.get(scene, t);
		}
		snapshot.sound = data.sounds.get(scene);
		return snapshot;
	}

	void SceneBank::pasteSteps(SequencerData &data, int scene, const SceneSnapshot &snapshot)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			for (size_t s = 0; s < SEQ_CAPACITY; ++s)
				write(snapshot.tracks[static_cast<size_t>(t)][s], data.steps(scene, t)[s]);
			for (size_t c = 0; c < SEQ_CURVES; ++c)
				data.scenes[scene].curveTargets[static_cast<size_t>(t)][c].store(snapshot.curveTargets[static_cast<size_t>(t)][c]);
			data.scenes[scene].bars[static_cast<size_t>(t)].store(snapshot.bars[static_cast<size_t>(t)]);
			data.phrases.restore(scene, t, snapshot.phrases[static_cast<size_t>(t)]);
		}
	}

	void SceneBank::paste(SequencerData &data, int scene, const SceneSnapshot &snapshot)
	{
		pasteSteps(data, scene, snapshot);
		data.scenes[scene].timing.store(snapshot.timing);
		if (snapshot.sound)
			data.sounds.set(scene, *snapshot.sound);
		else
			data.sounds.clear(scene);
	}

	int SceneBank::cloneTarget(const SequencerData &data, int scene)
	{
		const int bank = bankOf(scene);
		for (int offset = 1; offset < SEQ_SCENES_PER_BANK; ++offset)
		{
			const int target = index(bank, (slotOf(scene) + offset) % SEQ_SCENES_PER_BANK);
			if (!data.isEdited(target))
				return target;
		}
		return -1;
	}

	int SceneBank::clone(SequencerData &data, int scene)
	{
		const int target = cloneTarget(data, scene);
		if (target >= 0)
			paste(data, target, copy(data, scene));
		return target;
	}
}
