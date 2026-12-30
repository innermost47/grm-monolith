// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "models/sequencer/StepState.hpp"
#include "widgets/rolls/NotePreview.h"
#include "widgets/sequencer/steps/StepHand.h"

// Writes the steps of a track, open or folded: the note comes on a key that sounds, is heard, and goes only after a yes.
class StepPen
{
public:
	StepPen(UiContext &context, const StepHand &hand, int module);

	void place(instrument::StepState &step) const;
	void hear(int step); // as its track plays it
	void remove(juce::Component &from, int step, std::function<void()> then);

private:
	UiContext &ui;
	const StepHand &hand;
	const int module;
	NotePreview preview;
};
