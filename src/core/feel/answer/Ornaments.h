// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/dice/SeededChance.hpp"
#include "core/feel/answer/StrokeParts.h"
#include "models/feel/answer/GrooveSheet.hpp"
#include "models/feel/RhythmLean.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// What a drummer puts round a base, whoever wrote it: light strokes in its holes, a run towards a deep one, three for two on a beat that
	// is free. Each has its rank, so the same ones come and go with the intensity. A head that still rings has fewer, and no hand is asked
	// for more than it can. Neither allocates nor waits: the audio thread uses it too.
	class Ornaments
	{
	public:
		Ornaments(const SequencerGrid &itsGrid, const StrokeParts &itsParts, double secondsOfAStep, const SeededChance &itsChance, const RhythmLean *itsLean = nullptr)
			: grid(itsGrid), parts(itsParts), chance(itsChance), seconds(secondsOfAStep), lean(itsLean != nullptr && itsLean->any() ? itsLean : nullptr) {}
		void around(const GrooveSheet &base, GrooveSheet &found, bool threes = true) const; // added to `found`, that has the base; threes: off the steps

	private:
		struct Place
		{
			const GrooveStroke *stroke = nullptr; // of the base, there
			bool ternary = false;				  // three for two pass over it
		};
		using Places = std::array<Place, SEQ_CAPACITY>;
		void ternary(Places &places, GrooveSheet &found) const;
		void between(const Places &places, GrooveSheet &found) const;
		GrooveStroke stroke(double at, double rank, int strength, double leans = 0.0) const; // leans: how much firmer than its place says
		void join(GrooveStroke &one) const; // the figure of another musician: sooner and firmer on his accents, later beside them
		int threes(int start) const;		// what he plays on that beat: 1 three for two, -1 something else, 0 nothing
		double covering(const Places &places, int step) const; // 1 on a stroke that has just been struck, 0 once it has faded
		void spare(GrooveSheet &found, int from) const; // the hands: those from there on give way
		bool hasTime(const GrooveSheet &found, int count, double at) const; // among the first `count`
		int salt(int step) const { return grid.barCount() > 1 && step >= grid.count() - grid.barSteps() / 2 ? 1 : 0; } // the end of a long loop is its own

		const SequencerGrid grid;
		const StrokeParts &parts;
		const SeededChance chance;
		const double seconds;
		const RhythmLean *lean; // nullptr when there is none
	};
}
