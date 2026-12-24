// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../core/DrawPlan.h"
#include "UiContext.h"

// The dice: notes drawn at random on a track, in the key of the sequencer, or among the strokes of a drum. They write its steps, or the
// notes of its phrase, whose curves stay. The tracks that follow it are drawn after it (DrawPlan); one undo takes everything back. They
// write over what they drew themselves without a word, and ask before the notes of a phrase that a hand wrote go.
class RandomNotes
{
public:
	static bool canDraw(UiContext &context, instrument::PatternId pattern);
	static void roll(UiContext &context, juce::Component &asked, int track);
	static void rollAll(UiContext &context, juce::Component &asked); // every track that plays its steps, or has a blank roll
	static juce::String followers(UiContext &context, int track);	 // "Beta, Gamma": who would be drawn with it, now

private:
	static instrument::DrawPlan plan(UiContext &context, const instrument::DrawPlan::Order &asked);
	static void run(UiContext &context, juce::Component &asked, const instrument::DrawPlan &plan);
	static void draw(UiContext &context, instrument::PatternId pattern, const instrument::DrawPlan &plan);
};
