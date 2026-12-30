// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <random>
#include <vector>
#include "core/dice/IntensityLaw.hpp"
#include "models/dice/Company.hpp"
#include "models/dice/DrawRules.hpp"
#include "models/dice/DrawnStep.hpp"
#include "models/feel/answer/GrooveSheet.hpp"
#include "models/feel/HeardStep.hpp"
#include "models/tuning/MusicalScale.hpp"
#include "models/dice/RhythmRules.hpp"
#include "models/sequencer/SequencerGrid.hpp"
#include "models/feel/answer/StrokeSpot.hpp"

namespace instrument
{
	// Steps drawn at random, as music is written, alone or beside what another track plays, all of it or its rhythm or its notes alone. Notes come on the strong places of the bar; a question and its answer share their
	// rhythm, and the opening comes back. A melody stays in its scale and round its centre, goes mostly by small steps (MelodyConstants),
	// rests on its strong notes, leaves its middle open and comes home at the end. The strokes of a drum make a base that
	// comes back, from the deepest, on the strong places, to the lightest, that go round it. How many notes, how strong, how far apart: all of it follows one intensity, and leaves room to what the
	// others play.
	class MelodyDraw
	{
	public:
		explicit MelodyDraw(const SequencerGrid &grid, unsigned seed);

		void keep(std::vector<DrawnStep> written, DrawWhat drawn); // what is there already, and what of it changes
		void listen(std::vector<HeardStep> played, DrawBeside how); // step by step, as long as the grid
		void feel(double intensity) { law = IntensityLaw(intensity); }
		void among(Company others); // over its grid
		std::vector<DrawnStep> melody(const MusicalScale &scale, int root, int centre, int lowest = SEQ_NOTE_MIN);
		std::vector<DrawnStep> strokes(std::vector<StrokeSpot> spots); // a rhythm for them (Groove, Ornaments)
		void pace(double secondsOfAStep) { seconds = secondsOfAStep; } // what a hand and a head that rings have time for
		// What is drawn may stand off the steps: three for two.
		void loosen() { free = true; }
		void roll() { fingers = true; } // hands that can roll, where what is drawn may stand off the steps
		const std::vector<GrooveStroke> &between() const { return off; } // those of the last strokes()
		static std::vector<bool> spread(int notes, int steps); // as evenly as they can be

	private:
		int level(int step) const; // in the bar, 0 the strongest
		std::vector<bool> rhythm(const RhythmRules &rules);
		std::vector<bool> beaten(bool grounded); // the rhythm of a drum
		std::vector<DrawnStep> groove(const std::vector<StrokeSpot> &spots, bool grounded);
		double rankAmong(const GrooveStroke &stroke, double room) const;
		void addRolls(const GrooveSheet &rolls, double reach, double room); // whole or not at all, to what stands off the steps
		bool inRoll(double at) const;
		void clearCrossed(const std::vector<DrawnStep> &steps);
		// Its keys from the deepest to the lightest, none to leave the notes alone.
		void surprise(std::vector<DrawnStep> &steps, const std::vector<int> &keys);
		void fill(std::vector<DrawnStep> &steps, const std::vector<int> &keys) const; // the last beat
		std::vector<bool> evenly(const RhythmRules &rules, double room);
		double beside(int step, double chance) const; // what the other track makes of it
		bool minds() const { return company.players > 0 && (other.empty() || manner != DrawAlong); } // the others; else it was told where to play
		double roomFor(const RhythmRules &rules) const; // what the others leave, 1 for all of it
		double likely(int step, const RhythmRules &rules, double room) const;
		bool hearsAgain(int step) const;			   // the other plays there what it played under the opening
		double agreement(int note, int step) const;	   // with what rings there
		// What slides, what is held.
		void join(std::vector<DrawnStep> &steps, const std::vector<int> &played);
		void sing(std::vector<DrawnStep> &steps, const std::vector<int> &played);	// its notes, all of them
		bool echoes(const std::vector<DrawnStep> &steps, int step) const; // it was there, as the opening has it: it goes with it
		int strokeOn(const std::vector<StrokeSpot> &spots, const std::vector<int> &keys, int step); // from the centre to the rim
		double weight(int note, int before, bool strong) const;
		int pick(const std::vector<int> &notes, const std::vector<double> &weights);
		int next(int before, int step, int repeats);
		int home(int near, int semitones) const; // the nearest note that stands this far above the root, -1 for none
		int neighbour(int note, int way) const;
		std::vector<DrawnStep> written(const std::vector<bool> &played);
		bool chance(double of) { return std::bernoulli_distribution(of)(random); }

		const SequencerGrid grid;
		int part = 1; // steps of a question, or of its answer
		std::mt19937 random;
		MusicalScale scale;
		int root = 0, centre = 60, low = SEQ_NOTE_MIN;
		std::vector<DrawnStep> kept;
		DrawWhat what = DrawAll;
		std::vector<HeardStep> other;
		Company company;
		IntensityLaw law;
		DrawBeside manner = DrawAnswers;
		std::vector<GrooveStroke> off;
		double seconds = 0.0; // of a step; 0 when nobody knows
		bool free = false, fingers = false;
		std::vector<int> notes; // of the scale, all those a step can hold
	};
}
