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
			apply(waiting, engine);
	}

	void PatternSoundSwitch::startPattern(int pattern, Engine &engine)
	{
		waiting = -1;
		if (pattern < 0 || pattern == data.soundPattern.load())
			return; // silence keeps the sound; the same pattern again keeps its own
		if (!data.sounds.has(pattern))
		{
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
		// The parameters still hold the previous pattern's sound until PatternSoundSync writes this one and raises
		// the generation: models solved from them before that are stale.
		minimumGeneration = data.soundGeneration.load() + 1;
		data.soundPattern.store(pattern);
		waiting = -1;
		return true;
	}
}
