// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/RollSwitch.h"
#include "core/PhraseEdit.h"
#include "core/PhraseLine.h"

namespace instrument
{
	Phrase RollSwitch::to(RollKind kind, const Phrase *current, PatternState::TrackSteps &steps, const SequencerGrid &grid, int emptyNote)
	{
		auto phrase = current != nullptr ? *current : PhraseEdit::fromSteps(steps, grid, emptyNote);
		const bool playing = current != nullptr && current->enabled;
		if (kind == RollKind::Steps)
		{
			if (playing)
				leave(phrase, steps, grid);
		}
		else if (!playing)
			play(phrase, steps, grid, kind == RollKind::Drone, emptyNote);
		phrase.enabled = kind != RollKind::Steps;
		phrase.automates = !phrase.enabled;
		phrase.drone = kind == RollKind::Drone;
		phrase.arrange();
		return phrase;
	}

	void RollSwitch::leave(Phrase &phrase, PatternState::TrackSteps &steps, const SequencerGrid &grid)
	{
		auto &aside = phrase.asides[phrase.drone];
		aside = {phrase.notes, {}, {}, phrase.chords};
		if (phrase.drone) // no step says a line: they stay as they were
			std::swap(aside.pitch, phrase.curve(LfoPitch));
		else if (const bool held = phrase.notes.size() == 1 && phrase.notes.front().start == 0.0 && phrase.notes.front().length >= phrase.length;
				 !held || !PhraseEdit::notesOf(steps, grid, grid.patternQuarters()).empty()) // a held note that was only offered is not a step
			PhraseEdit::toSteps(phrase, steps, grid);
		aside.steps = PhraseEdit::notesOf(steps, grid, phrase.length);
		PhraseEdit::takeSteps(phrase, aside.steps);
	}

	void RollSwitch::play(Phrase &phrase, const PatternState::TrackSteps &steps, const SequencerGrid &grid, bool drone, int emptyNote)
	{
		const auto &aside = phrase.asides[drone];
		const auto told = PhraseEdit::notesOf(steps, grid, phrase.length);
		if (!aside.empty() && (drone || aside.steps == told))
		{
			phrase.notes = aside.notes;
			phrase.chords = aside.chords;
			if (drone)
				phrase.curve(LfoPitch) = aside.pitch;
			return;
		}
		if (phrase.locked[NOTE_LANE] && !phrase.notes.empty())
			return;
		const auto first = told.empty() ? PhraseNote{0.0, phrase.length, emptyNote, SEQ_DEFAULT_VELOCITY} : told.front();
		if (drone || told.empty())
		{
			PhraseLine::hold(phrase, first.note, first.velocity); // one breath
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
