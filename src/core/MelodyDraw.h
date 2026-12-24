// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <random>
#include <vector>
#include "core/IntensityLaw.hpp"
#include "models/Company.hpp"
#include "models/DrawRules.hpp"
#include "models/DrawnStep.hpp"
#include "models/HeardStep.hpp"
#include "models/MusicalScale.hpp"
#include "models/RhythmRules.hpp"
#include "models/SequencerGrid.hpp"
#include "models/StrokeSpot.hpp"

namespace instrument
{
	// Steps drawn at random, as music is written, alone or beside what another track plays, all of it or its rhythm or its notes alone. Notes come on the strong places of the bar; a question and its answer share their
	// rhythm, and the opening comes back. A melody stays in its scale and round its centre, goes mostly by small steps (MelodyConstants),
	// rests on its strong notes, leaves its middle open and comes home at the end. The strokes of a drum go from the deepest, on the
	// strong places, to the lightest. How many notes, how strong, how far apart: all of it follows one intensity, and leaves room to what the
	// others play. It may also go on from what is there: some notes come, go or move, the others stay.
	class MelodyDraw
	{
	public:
		explicit MelodyDraw(const SequencerGrid &grid, unsigned seed);

		void keep(std::vector<DrawnStep> written, DrawWhat drawn); // what is there already, and what of it changes
		void listen(std::vector<HeardStep> played, DrawBeside how); // step by step, as long as the grid
		void feel(double intensity) { law = IntensityLaw(intensity); }
		void among(Company others); // over its grid
		void vary() { varies = std::any_of(kept.begin(), kept.end(), [](const DrawnStep &one) { return one.gate; }); } // after keep()
		std::vector<DrawnStep> melody(const MusicalScale &scale, int root, int centre, int lowest = SEQ_NOTE_MIN);
		std::vector<DrawnStep> strokes(std::vector<StrokeSpot> spots);
		static std::vector<bool> spread(int notes, int steps); // as evenly as they can be

	private:
		int level(int step) const; // in the bar, 0 the strongest
		std::vector<bool> rhythm(const RhythmRules &rules);
		std::vector<bool> beaten(bool grounded); // the rhythm of a drum
		// Its keys from the deepest to the lightest, none to leave the notes alone.
		void surprise(std::vector<DrawnStep> &steps, const std::vector<int> &keys);
		void fill(std::vector<DrawnStep> &steps, const std::vector<int> &keys) const; // the last beat
		std::vector<bool> varied(const RhythmRules &rules); // what is there, a few notes more or less
		int change(std::vector<bool> &played, const std::vector<double> &likely, bool more); // one note, wherever it comes back; how many moved
		std::vector<bool> evenly(const RhythmRules &rules, double room);
		double beside(int step, double chance) const; // what the other track makes of it
		bool minds() const { return company.players > 0 && (other.empty() || manner != DrawAlong); } // the others; else it was told where to play
		double roomFor(const RhythmRules &rules) const; // what the others leave, 1 for all of it
		double likely(int step, const RhythmRules &rules, double room) const;
		bool hearsAgain(int step) const;			   // the other plays there what it played under the opening
		double agreement(int note, int step) const;	   // with what rings there
		// What slides, what is held: of every note, or of those that are new, or have a new one after them.
		void join(std::vector<DrawnStep> &steps, const std::vector<int> &played);
		void sing(std::vector<DrawnStep> &steps, const std::vector<int> &played);	// its notes, all of them
		void singOn(std::vector<DrawnStep> &steps, const std::vector<int> &played); // those that come or move
		bool stays(int step) const { return varies && kept[static_cast<std::size_t>(step)].gate; }
		bool echoes(const std::vector<DrawnStep> &steps, int step) const; // it was there, as the opening has it: it goes with it
		int strokeOn(const std::vector<StrokeSpot> &spots, const std::vector<int> &keys, int step); // from the centre to the rim
		double weight(int note, int before, bool strong) const;
		int pick(const std::vector<int> &notes, const std::vector<double> &weights);
		int next(int before, int step, int repeats, int after = -1);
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
		bool varies = false;
		DrawBeside manner = DrawAnswers;
		std::vector<int> notes; // of the scale, all those a step can hold
	};
}
