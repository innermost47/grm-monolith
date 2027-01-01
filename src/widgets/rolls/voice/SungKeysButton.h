// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"

// Each key sings the next syllable of the song, or is a note again: over the notes of a voice roll, whatever is beside them.
class SungKeysButton final : public juce::TextButton
{
public:
	explicit SungKeysButton(UiContext &context);
	void follow(int module); // as its keys are now
	void fit(bool whole) { setButtonText(whole ? "Keys sing the words" : "Keys sing"); }

private:
	UiContext &ui;
	int track = 0;
};
