// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "core/sequencer/EditHistory.h"
#include "core/sequencer/StepEdit.h"
#include "models/sequencer/ClipAct.hpp"
#include "models/sequencer/SequenceClipboard.hpp"
#include "widgets/rolls/phrase/PhraseSheet.h"

// The steps in the hand, shared by the lanes: which track was touched last, which of its steps are selected, and what was copied.
class StepSheet
{
public:
	using Stretch = instrument::StepEdit::Stretch;
	StepSheet(instrument::SequencerData &data, instrument::EditHistory &history) : sequencer(data), edits(history) {}

	int getTrack() const { return track; }
	void touch(int touched); // the selection of another track goes
	void select(int touched, Stretch steps);
	void clear() { select(track, {0, 0}); }
	bool hasSelection() const { return selection.second > selection.first; }
	bool holds(int which, int step) const { return which == track && step >= selection.first && step < selection.second; }
	const Stretch &selected() const { return selection; }

	// On what is selected in this track, or else, when none of it is in sight, on `page`, the steps shown. Returns where it wrote.
	Stretch act(instrument::ClipAct act, int touched, Stretch page);

	bool framing = false; // a drag selects, instead of writing
	instrument::SequenceClipboard clipboard;
	PhraseSheet::Asking confirm = [](bool, const juce::String &, const juce::String &, std::function<void()> then) { then(); };
	std::function<void()> onChange; // the track or the selection

private:
	void edit(const std::function<void()> &change);

	instrument::SequencerData &sequencer;
	instrument::EditHistory &edits;
	int track = 0;
	Stretch selection{0, 0};
};
