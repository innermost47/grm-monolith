// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/DrawPlan.h"
#include "models/Company.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// The dice: notes drawn at random on a track, in the key of the sequencer, or among the strokes of a drum. They write its steps, or the
	// notes of its phrase, whose curves stay. The tracks that follow it are drawn after it (DrawPlan); one undo takes everything back. Each hears
	// all the others and leaves them room, and is as intense as its knob or the wave says (DiceWave).
	// It writes over whatever is there and never asks, so that nothing stops who plays: one undo gives it back. On the thread of the interface, window or not.
	class NoteDice
	{
	public:
		explicit NoteDice(GrmMonolithAudioProcessor &owner);
		bool canDraw(PatternId pattern) const;
		DrawPlan one(int track) const;																  // the pattern it shows, and those that follow it
		DrawPlan these(const std::vector<int> &tracks) const;										  // the patterns they show, the most intense first
		std::vector<int> playing() const;															  // the tracks of every() whose module is on, or all of them
		DrawPlan every() const;																		  // every track that plays its steps, or has a roll that no hand wrote
		static juce::String named(const DrawPlan &plan, const std::function<bool(PatternId)> &which); // "Beta, Gamma"
		// `series`: the throws that have the same one are undone together, 0 for one alone.
		void roll(const DrawPlan &plan, int series = 0) const;
		bool joins(int track) const; // the dice of the sequencer throw it

	private:
		DrawPlan plan(const DrawPlan::Order &asked) const;
		void draw(PatternId pattern, const DrawPlan &plan, unsigned awaited) const;
		Company companyOf(PatternId pattern, const DrawPlan &plan, const SequencerGrid &grid, unsigned awaited) const; // but these tracks, about to change
		Phrase::Notes writtenIn(PatternId pattern) const;
		bool isOn(int track) const;
		bool playsItself(int track) const;
		bool isFree(PatternId pattern) const;
		int lowestOf(int track) const;
		GrmMonolithAudioProcessor &processor;
		SequencerData &data;
	};
}
