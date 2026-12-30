// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/steps/StepSheet.h"

using instrument::ClipAct;
using instrument::StepEdit;

void StepSheet::touch(int touched)
{
	if (touched != track)
		select(touched, {0, 0});
}

void StepSheet::select(int touched, Stretch steps)
{
	track = touched;
	selection = steps;
	if (onChange)
		onChange();
}

void StepSheet::edit(const std::function<void()> &change)
{
	edits.beginSequence();
	change();
	edits.endSequence();
	if (onChange)
		onChange();
}

StepSheet::Stretch StepSheet::act(ClipAct act, int touched, Stretch page)
{
	touch(touched);
	const int count = sequencer.trackGrid(track).count();
	if (selection.second > count) // the track was made shorter since
		selection = {0, 0};
	const bool own = hasSelection() && selection.first < page.second && selection.second > page.first; // out of sight, it is forgotten
	const auto piece = own ? selection : page;
	Stretch written{0, 0};
	switch (act)
	{
	case ClipAct::SelectAll: select(track, {0, count}); break;
	case ClipAct::Copy: clipboard.take(StepEdit::copy(sequencer, track, piece)); break;
	case ClipAct::Cut:
		clipboard.take(StepEdit::copy(sequencer, track, piece));
		edit([&] { StepEdit::silence(sequencer, track, piece); });
		break;
	case ClipAct::Paste:
		if (!clipboard.steps.empty())
			edit([&] { written = StepEdit::paste(sequencer, track, piece.first, clipboard.steps); });
		break;
	case ClipAct::Duplicate:
		edit([&] { written = StepEdit::paste(sequencer, track, piece.second, StepEdit::copy(sequencer, track, piece)); });
		if (written.second > written.first)
			select(track, written); // once more goes on from there
		break;
	case ClipAct::Delete:
		if (own && StepEdit::written(sequencer, track, piece))
			confirm(true, "Delete notes", "Delete the notes of the selected steps?", [this, piece] { edit([&] { StepEdit::silence(sequencer, track, piece); }); });
		break;
	}
	return written;
}
