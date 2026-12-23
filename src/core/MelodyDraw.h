// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include <vector>
#include "models/DrawnStep.hpp"
#include "models/MusicalScale.hpp"
#include "models/SequencerGrid.hpp"
#include "models/StrokeSpot.hpp"

namespace instrument
{
	// Steps drawn at random, as music is written. Notes come on the strong places of the bar; a question and its answer share their
	// rhythm, and the opening comes back. A melody stays in its scale and round its centre, goes mostly by small steps (MelodyConstants),
	// rests on its strong notes, leaves its middle open and comes home at the end. The strokes of a drum go from the deepest, on the
	// strong places, to the lightest.
	class MelodyDraw
	{
	public:
		explicit MelodyDraw(const SequencerGrid &grid, unsigned seed);

		std::vector<DrawnStep> melody(const MusicalScale &scale, int root, int centre, int lowest = SEQ_NOTE_MIN);
		std::vector<DrawnStep> strokes(std::vector<StrokeSpot> spots);

	private:
		int level(int step) const; // in the bar, 0 the strongest
		std::vector<bool> rhythm(const double (&chances)[4]);
		double weight(int note, int before, bool strong) const;
		int pick(const std::vector<int> &notes, const std::vector<double> &weights);
		int next(int before, bool strong, int repeats);
		int home(int near, int semitones) const; // the nearest note that stands this far above the root, -1 for none
		int neighbour(int note, int way) const;
		std::vector<DrawnStep> written(const std::vector<bool> &played);
		bool chance(double of) { return std::bernoulli_distribution(of)(random); }

		const SequencerGrid grid;
		int part = 1; // steps of a question, or of its answer
		std::mt19937 random;
		MusicalScale scale;
		int root = 0, centre = 60, low = SEQ_NOTE_MIN;
		std::vector<int> notes; // of the scale, all those a step can hold
	};
}
