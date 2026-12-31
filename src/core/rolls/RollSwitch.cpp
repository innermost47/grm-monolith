// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/RollSwitch.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/PhraseLine.h"
#include <memory>

namespace instrument
{
	namespace
	{
		std::size_t asideOf(RollKind kind) { return kind == RollKind::Paint ? 2 : kind == RollKind::Drone ? 1 : 0; }
	}

	Phrase RollSwitch::to(RollKind kind, const Phrase *current, TrackPattern::Steps &steps, const SequencerGrid &grid)
	{
		auto phrase = current != nullptr ? *current : PhraseEdit::fromSteps(steps, grid);
		const bool playing = current != nullptr && current->enabled;
		if (kind == RollKind::Steps)
		{
			if (playing)
				leave(phrase, steps, grid);
		}
		else if (!playing)
			play(phrase, steps, grid, kind);
		phrase.enabled = kind != RollKind::Steps;
		phrase.automates = !phrase.enabled;
		phrase.paint = kind == RollKind::Paint;
		phrase.drone = kind == RollKind::Drone;
		phrase.flute = kind == RollKind::Flute;
		phrase.voice = kind == RollKind::Voice;
		phrase.arrange();
		return phrase;
	}

	Phrase RollSwitch::blank(RollKind kind, const SequencerGrid &grid)
	{
		const auto pattern = std::make_unique<TrackPattern>();
		return to(kind, nullptr, pattern->steps, grid);
	}

	void RollSwitch::leave(Phrase &phrase, TrackPattern::Steps &steps, const SequencerGrid &grid)
	{
		auto &aside = phrase.asides[asideOf(of(&phrase))];
		aside = {phrase.notes, {}, {}, phrase.chords};
		if (phrase.drone) // no step says a line: they stay as they were
			std::swap(aside.pitch, phrase.curve(LfoPitch));
		else
			PhraseEdit::toSteps(phrase, steps, grid);
		aside.steps = PhraseEdit::notesOf(steps, grid, phrase.length);
		PhraseEdit::takeSteps(phrase, aside.steps);
	}

	void RollSwitch::play(Phrase &phrase, const TrackPattern::Steps &steps, const SequencerGrid &grid, RollKind kind)
	{
		const bool drone = kind == RollKind::Drone;
		const auto &aside = phrase.asides[asideOf(kind)];
		const auto told = PhraseEdit::notesOf(steps, grid, phrase.length);
		if (!aside.empty() && ((kind != RollKind::Piano && kind != RollKind::Flute && kind != RollKind::Voice) || aside.steps == told))
		{
			phrase.notes = aside.notes;
			phrase.chords = aside.chords;
			if (drone)
				phrase.curve(LfoPitch) = aside.pitch;
			return;
		}
		if (phrase.locked[NOTE_LANE] && !phrase.notes.empty())
			return;
		if (drone && !told.empty())
		{
			PhraseLine::hold(phrase, told.front().note, told.front().velocity); // one breath
			phrase.chords = true;
		}
		else
		{
			PhraseEdit::takeSteps(phrase, told);
			for (auto &note : phrase.notes)
				note.settle(phrase.quantize.on());
		}
	}
}
