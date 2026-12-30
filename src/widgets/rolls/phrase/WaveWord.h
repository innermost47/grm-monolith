// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/rolls/phrase/PhraseSheet.h"

// Why a line painted with Animate rests, in a few words. Nothing while it moves.
class WaveWord
{
public:
	static juce::String of(const PhraseSheet &sheet, bool rested); // rested: for longer than the time between two strokes
};
