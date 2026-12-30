// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/PatternBank.h"

namespace instrument
{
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

	PatternSnapshot::Shared PatternBank::copy(const SequencerData &data, PatternId id)
	{
		if (!data.isEdited(id) && !data.phrases.isLent(id) && !data.hasSettings(id) && !data.patterns.read(id).lentBars.load())
			return nullptr;
		auto snapshot = std::make_shared<PatternSnapshot>();
		snapshot->written = data.isEdited(id) || data.hasSettings(id);
		snapshot->draw = data.drawOf(id);
		snapshot->lent = !snapshot->written;
		const auto &pattern = data.patterns.read(id);
		snapshot->bars = pattern.bars.load();
		for (size_t s = 0; s < SEQ_CAPACITY; ++s)
			snapshot->steps[s] = read(pattern.steps[s]);
		for (size_t c = 0; c < SEQ_CURVES; ++c)
			snapshot->curveTargets[c] = pattern.curveTargets[c].load();
		snapshot->phrase = data.phrases.get(id);
		return snapshot;
	}

	void PatternBank::paste(SequencerData &data, PatternId id, const PatternSnapshot::Shared &snapshot)
	{
		if (snapshot == nullptr)
			return data.resetPattern(id);
		auto &pattern = data.patterns.write(id);
		for (size_t s = 0; s < SEQ_CAPACITY; ++s)
			write(snapshot->steps[s], pattern.steps[s]);
		for (size_t c = 0; c < SEQ_CURVES; ++c)
			pattern.curveTargets[c].store(snapshot->curveTargets[c]);
		pattern.bars.store(snapshot->bars);
		data.drawOf(id) = snapshot->draw;
		if (snapshot->draw.track.load() == id.track)
			data.drawOf(id).track.store(DrawRules::ALONE);
		if (snapshot->lent)
			pattern.borrow(data.drawOf(id));
		else
			pattern.lentBars.store(0);
		data.phrases.restore(id, snapshot->phrase);
		pattern.configured.store(snapshot->written && !data.isEdited(id));
	}

	PatternId PatternBank::cloneTarget(const SequencerData &data, PatternId id)
	{
		const auto sound = id.track < NUM_MODULES ? data.sounds.get(id.scene) : std::nullopt;
		for (int offset = 1; offset < SEQ_PATTERNS; ++offset)
		{
			const PatternId target{id.scene, id.track, (id.pattern + offset) % SEQ_PATTERNS};
			if (sound && target.pattern > 0 && sound->instruments[static_cast<std::size_t>(id.track)].isSettled(target.pattern))
				continue;
			if (!data.isEdited(target) && !data.hasSettings(target))
				return target;
		}
		return {};
	}
}
