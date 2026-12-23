// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "UiContext.h"

// Notes drawn at random on a track, in the key of the sequencer, or among the strokes of a drum: its steps, or the notes of its phrase,
// whose curves stay.
class RandomNotes
{
public:
	static bool canDraw(UiContext &context, int track);
	static void draw(UiContext &context, int track);
	static void drawSteps(UiContext &context); // of every track that plays its steps
};
