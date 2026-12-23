// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/HeardSteps.h"
#include "core/Tuning.h"

namespace instrument
{
	namespace
	{
		unsigned bitOf(int note) { return 1u << Tuning::pitchClass(note); }

		HeardStep inSteps(const TrackPattern::Steps &steps, const SequencerGrid &own, int step)
		{
			const int here = step % own.count();
			HeardStep heard;
			heard.struck = steps[static_cast<std::size_t>(here)].gate.load();
			// The last note still rings: as long as it is held, or for a beat.
			for (int back = 0; back <= here; ++back)
				if (const auto &one = steps[static_cast<std::size_t>(here - back)]; one.gate.load())
				{
					if (one.hold.load() || back < own.division())
						heard.notes = bitOf(one.note.load());
					break;
				}
			return heard;
		}

		HeardStep inPhrase(const Phrase &phrase, double from, double step)
		{
			HeardStep heard;
			const double at = phrase.fold(from);
			if (at < 0.0)
				return heard;
			phrase.eachSounding(at + 0.5 * step, [&](const PhraseNote &note)
			{
				heard.notes |= bitOf(note.note);
				return true;
			});
			// A hand strikes a little before or after its step.
			const double turn = phrase.looping() ? phrase.loopEnd - phrase.loopStart : phrase.length;
			for (const auto &note : phrase.notes)
				heard.struck |= !note.tied && ((note.start >= at - 0.5 * step && note.start < at + 0.5 * step) || note.start - turn >= at - 0.5 * step);
			return heard;
		}
	}

	std::vector<HeardStep> HeardSteps::of(const SequencerData &data, int track, const SequencerGrid &grid)
	{
		std::vector<HeardStep> heard;
		const auto id = data.shown(track);
		const auto phrase = data.phrases.enabled(id) ? data.phrases.get(id) : nullptr;
		for (int i = 0; i < grid.count(); ++i)
			heard.push_back(phrase != nullptr ? inPhrase(*phrase, i * grid.quarters(), grid.quarters()) : inSteps(data.steps(id), data.trackGrid(id), i));
		return heard;
	}
}
