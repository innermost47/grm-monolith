// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/scenes/SceneBank.h"
#include "core/sequencer/PatternBank.h"

namespace instrument
{
	std::string SceneBank::name(int scene)
	{
		return std::string(1, static_cast<char>('A' + bankOf(scene))) + std::to_string(slotOf(scene) + 1);
	}

	SceneSnapshot SceneBank::copy(const SequencerData &data, int scene)
	{
		SceneSnapshot snapshot;
		snapshot.timing = data.scenes[scene].timing.load();
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			snapshot.chosen[static_cast<size_t>(t)] = data.chosen(scene, t).pattern;
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				snapshot.patterns[static_cast<size_t>(t)][static_cast<size_t>(p)] = PatternBank::copy(data, {scene, t, p});
		}
		snapshot.sound = data.sounds.get(scene);
		return snapshot;
	}

	void SceneBank::pasteMusic(SequencerData &data, int scene, const SceneSnapshot &snapshot, const SceneSnapshot &now)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				if (const PatternId id{scene, t, p}; !PatternSnapshot::same(snapshot.pattern(t, p), now.pattern(t, p)))
				{
					PatternBank::paste(data, id, snapshot.pattern(t, p));
					data.show(id);
				}
	}

	void SceneBank::paste(SequencerData &data, int scene, const SceneSnapshot &snapshot)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				PatternBank::paste(data, {scene, t, p}, snapshot.pattern(t, p));
			data.choose({scene, t, snapshot.chosen[static_cast<size_t>(t)]});
		}
		data.scenes[scene].timing.store(snapshot.timing);
		if (snapshot.sound)
			data.sounds.place(scene, *snapshot.sound);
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
