// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PatternSoundSolver.h"
#include "core/NetworkSolver.h"

namespace instrument
{
	PatternSoundSolver::PatternSoundSolver(const SequencerData &sequencer, TripleBuffer<PatternModel> &out)
		: data(sequencer), output(out) {}

	bool PatternSoundSolver::update(double sampleRate, RoomDesignCache *roomCache)
	{
		const int pattern = data.requestedSound.load();
		// Read before the sound: a sound changed in between is newer than its tag, and solved again next time.
		const std::uint32_t version = data.sounds.version(pattern);
		if (version == 0 || sampleRate <= 0.0)
			return false;
		if (pattern == solvedPattern && version == solvedVersion && sampleRate == solvedRate)
			return false;

		solvedPattern = pattern;
		solvedVersion = version;
		solvedRate = sampleRate;
		if (!data.sounds.settingsOf(pattern, settings))
			return false;
		auto &slot = output.writeSlot();
		if (!NetworkSolver::solve(settings, sampleRate, slot.model, roomCache))
			return false;
		slot.pattern = pattern;
		slot.version = version;
		output.publish();
		return true;
	}
}
