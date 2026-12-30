// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/FeelFigure.h"
#include "models/feel/Exchange.hpp"
#include "models/feel/Pocket.hpp"
#include "models/feel/Pulse.hpp"
#include "models/sequencer/SequencerGrid.hpp"

namespace instrument
{
	// Question and answer: a phrase stops dead, and one accompanist may take its rhythm up, for as long as it lasted, then leave the floor. An
	// answer is of the length of its question or on its pattern (tablafocus.com/glossary, jawab-sawal), and jazz musicians trade turns of one
	// length (Columbia Jazz Glossary, trading eights). Never at random, never each time either: what he heard decides, and whether his last answer was taken.
	// One at a time in the whole ensemble. Audio thread; neither allocates nor waits.
	class FeelExchange
	{
	public:
		struct Call // a musician whom the phrase has just silenced
		{
			int track = Exchange::NOBODY; // his first one
			double energy = 0.0, open = 0.0; // odds of effort; his knob, 0 to 1
			Pulse pulse;
		};
		void reset() { *this = {}; }

		// The phrase that has just stopped, from its last breath, or from a first beat. False when there is nothing to take up. bars begin at
		// `origin`; now: quarters.
		bool listen(const FeelFigure &heard, const SequencerGrid &grid, double origin, double now, double secondsPerQuarter);
		void weigh(const Call &call); // each of them; the best is kept
		bool answers(int source);	   // whether he takes the floor
		void returned();			   // the one who asked plays again
		void ignored();				   // he did not
		void drop() { now.track = Exchange::NOBODY; }

		const Exchange &current() const { return now; }
		bool installed() const { return trust > 0.0; } // the last answer was taken
		double odds(const Call &call) const;

	private:
		Exchange now;
		bool landed = false;
		double trust = 0.0, best = 0.0;
		int chosen = Exchange::NOBODY, last = Exchange::NOBODY; // who answers this time, who did the last time
	};
}
