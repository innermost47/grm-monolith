// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/dice/DrawPlan.h"
#include "widgets/shell/UiContext.h"

// The dice of the window (NoteDice). They never ask, even over handwritten notes: one undo gives those back. Dice that a pad keeps
// throwing (DicePads) stop instead.
class RandomNotes
{
public:
	static bool canDraw(UiContext &context, instrument::PatternId pattern);
	static void roll(UiContext &context, juce::Component &shown, int track);
	static void rollAll(UiContext &context, juce::Component &shown); // every track that plays its steps, or has a blank roll
	static juce::String followers(UiContext &context, int track);	 // "Beta, Gamma": who would be drawn with it, now

private:
	static void run(UiContext &context, juce::Component &shown, int button, const instrument::DrawPlan &plan);
};
