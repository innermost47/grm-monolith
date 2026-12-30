// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/dice/DrawPlan.h"
#include "models/dice/Company.hpp"
#include "models/feel/answer/GrooveStroke.hpp"
#include "models/modules/PlayerHead.hpp"
#include "models/sequencer/TrackPattern.hpp"

class GrmMonolithAudioProcessor;

namespace instrument
{
	// The dice: notes drawn at random on a track, in the key of the sequencer, or among the strokes of a drum. They write its steps, or the
	// notes of its phrase, whose curves stay. The tracks that follow it are drawn after it (DrawPlan); one undo takes everything back. Each hears
	// all the others and leaves them room, and is as intense as Feel has it (DiceHand). The drums of one musician are drawn as one (PlayerHands).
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
		// A pattern while it is drawn: its steps, or its phrase laid on steps.
		struct Sheet
		{
			PatternId id;
			SequencerGrid grid;
			bool written;
			Phrase phrase;
			std::unique_ptr<TrackPattern> pattern;
		};
		Sheet open(PatternId pattern) const;
		void put(Sheet &sheet, std::vector<DrawnStep> drawn, DrawWhat what, const std::vector<GrooveStroke> &between) const; // between: off the steps, for a phrase alone
		double secondsOf(const SequencerGrid &grid) const; // a step, at the tempo of now
		void draw(PatternId pattern, const DrawPlan &plan, unsigned awaited) const;
		void drawTogether(const DrawPlan::Order &patterns, const DrawPlan &plan, unsigned awaited) const;
		DrawPlan::Order playedWith(PatternId pattern, const DrawPlan &plan) const; // by the same musician in the same throw, itself first
		bool strikes(PatternId pattern) const; // a drum whose rhythm and strokes are drawn at once
		PlayerHead headOf(int track) const;
		std::vector<int> handsTaken(PatternId pattern, const DrawPlan &plan, const SequencerGrid &grid, unsigned awaited) const; // elsewhere, by the same musician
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
