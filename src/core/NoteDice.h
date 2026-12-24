// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/DrawPlan.h"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// The dice: notes drawn at random on a track, in the key of the sequencer, or among the strokes of a drum. They write its steps, or the
	// notes of its phrase, whose curves stay. The tracks that follow it are drawn after it (DrawPlan); one undo takes everything back.
	// It writes over whatever is there and never asks, so that nothing stops who plays: one undo gives it back. On the thread of the interface, window or not.
	class NoteDice
	{
	public:
		explicit NoteDice(GrmMonolithAudioProcessor &owner);
		bool canDraw(PatternId pattern) const;
		DrawPlan one(int track) const;	// the pattern it shows, and those that follow it
		DrawPlan every() const;			// every track that plays its steps, or has a roll that no hand wrote
		static juce::String named(const DrawPlan &plan, const std::function<bool(PatternId)> &which); // "Beta, Gamma"
		// `series`: the throws that have the same one are undone together, 0 for one alone.
		void roll(const DrawPlan &plan, int series = 0) const;

	private:
		DrawPlan plan(const DrawPlan::Order &asked) const;
		void draw(PatternId pattern, const DrawPlan &plan) const;
		int read(int track, const char *suffix) const;
		bool hasStrings(int track) const;
		bool playsItself(int track) const;
		bool isFree(PatternId pattern) const;
		int lowestOf(int track) const;
		GrmMonolithAudioProcessor &processor;
		SequencerData &data;
	};
}
