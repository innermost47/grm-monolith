// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PatternBank.h"

namespace instrument
{
	std::string PatternBank::name(int pattern)
	{
		return std::string(1, static_cast<char>('A' + bankOf(pattern))) + std::to_string(slotOf(pattern) + 1);
	}

	StepValues PatternBank::read(const StepState &step)
	{
		StepValues values{step.gate.load(), step.slide.load(), step.velocity.load(), step.note.load(), step.strikeZone.load(), step.hardness.load(), step.hold.load()};
		for (size_t c = 0; c < SEQ_CURVES; ++c)
			values.curves[c] = step.curves[c].load();
		return values;
	}

	void PatternBank::write(const StepValues &values, StepState &step)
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

	PatternSnapshot PatternBank::copy(const SequencerData &data, int pattern)
	{
		PatternSnapshot snapshot;
		snapshot.timing = data.patterns[pattern].timing.load();
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			for (size_t s = 0; s < SEQ_CAPACITY; ++s)
				snapshot.tracks[static_cast<size_t>(t)][s] = read(data.steps(pattern, t)[s]);
			for (size_t c = 0; c < SEQ_CURVES; ++c)
				snapshot.curveTargets[static_cast<size_t>(t)][c] = data.patterns[pattern].curveTargets[static_cast<size_t>(t)][c].load();
			snapshot.bars[static_cast<size_t>(t)] = data.patterns[pattern].bars[static_cast<size_t>(t)].load();
			snapshot.phrases[static_cast<size_t>(t)] = data.phrases.get(pattern, t);
		}
		snapshot.sound = data.sounds.get(pattern);
		return snapshot;
	}

	void PatternBank::pasteSteps(SequencerData &data, int pattern, const PatternSnapshot &snapshot)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			for (size_t s = 0; s < SEQ_CAPACITY; ++s)
				write(snapshot.tracks[static_cast<size_t>(t)][s], data.steps(pattern, t)[s]);
			for (size_t c = 0; c < SEQ_CURVES; ++c)
				data.patterns[pattern].curveTargets[static_cast<size_t>(t)][c].store(snapshot.curveTargets[static_cast<size_t>(t)][c]);
			data.patterns[pattern].bars[static_cast<size_t>(t)].store(snapshot.bars[static_cast<size_t>(t)]);
			data.phrases.restore(pattern, t, snapshot.phrases[static_cast<size_t>(t)]);
		}
	}

	void PatternBank::paste(SequencerData &data, int pattern, const PatternSnapshot &snapshot)
	{
		pasteSteps(data, pattern, snapshot);
		data.patterns[pattern].timing.store(snapshot.timing);
		if (snapshot.sound)
			data.sounds.set(pattern, *snapshot.sound);
		else
			data.sounds.clear(pattern);
	}

	int PatternBank::cloneTarget(const SequencerData &data, int pattern)
	{
		const int bank = bankOf(pattern);
		for (int offset = 1; offset < SEQ_PATTERNS_PER_BANK; ++offset)
		{
			const int target = index(bank, (slotOf(pattern) + offset) % SEQ_PATTERNS_PER_BANK);
			if (!data.isEdited(target))
				return target;
		}
		return -1;
	}

	int PatternBank::clone(SequencerData &data, int pattern)
	{
		const int target = cloneTarget(data, pattern);
		if (target >= 0)
			paste(data, target, copy(data, pattern));
		return target;
	}
}
