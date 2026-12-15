// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PatternSoundSwitch.h"

namespace instrument
{
	PatternSoundSwitch::PatternSoundSwitch(SequencerData &sequencer, TripleBuffer<PatternModel> &solvedSounds)
		: data(sequencer), solved(solvedSounds) {}

	void PatternSoundSwitch::reset()
	{
		waiting = -1;
		appliedVersion = 0;
		data.requestedSound.store(-1);
		data.soundPattern.store(-1);
	}

	void PatternSoundSwitch::request(int pattern)
	{
		data.requestedSound.store(pattern);
	}

	void PatternSoundSwitch::beginBlock(Engine &engine)
	{
		if (const auto *newest = solved.consume())
			latest = newest;
		if (waiting >= 0)
		{
			apply(waiting, engine);
			return;
		}

		// A saved preset can change the sound of the pattern already running. Apply its newly solved version as soon
		// as it is ready; merely selecting another pattern never changes this sound.
		const int current = data.soundPattern.load();
		if (current >= 0 && latest != nullptr && latest->pattern == current &&
			latest->version == data.sounds.version(current) && latest->version != appliedVersion)
			apply(current, engine);
	}

	void PatternSoundSwitch::startPattern(int pattern, Engine &engine)
	{
		waiting = -1;
		if (pattern < 0)
			return; // silence keeps the sound
		if (pattern == data.soundPattern.load())
		{
			if (data.sounds.has(pattern) && data.sounds.version(pattern) != appliedVersion && !apply(pattern, engine))
				waiting = pattern;
			return; // the same pattern keeps its sound, including a newly saved version of it
		}
		if (!data.sounds.has(pattern))
		{
			appliedVersion = 0;
			data.soundPattern.store(pattern); // no sound of its own: it plays on with the current one
			return;
		}
		if (!apply(pattern, engine))
			waiting = pattern;
	}

	bool PatternSoundSwitch::apply(int pattern, Engine &engine)
	{
		if (latest == nullptr || latest->pattern != pattern || latest->version != data.sounds.version(pattern) ||
			!engine.updateModel(latest->model))
			return false;
		// The parameters may still show another pattern's sound until PatternSoundSync notices the switch and raises
		// the generation: models solved before that are stale. A refreshed version of the same pattern needs no barrier.
		const int current = data.soundPattern.load();
		const bool switching = current != pattern;
		minimumGeneration = data.soundGeneration.load() + (switching ? 1u : 0u);
		appliedVersion = latest->version;
		data.soundPattern.store(pattern);
		waiting = -1;
		return true;
	}
}
