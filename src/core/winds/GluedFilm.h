// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/winds/PipeMembrane.h"

namespace instrument
{
	// The film of a pipe as its knob moves it under a held note: it slides along the pipe, and is glued or taken off without a jolt.
	class GluedFilm
	{
	public:
		void land(double wanted);	  // m from the mouth, at once: a new stroke starts from what the knob says. 0 for no film
		void aim(double wanted);
		bool advance(double seconds); // true when it stands elsewhere: the body has to be set up again
		double place() const { return at; }
		// See PipeMembrane. Only while there is a pipe to stand on.
		void tune(double radius, double frequency, double loud, double sampleRate);
		void leave() { glued = fresh = false; } // nothing holds it any more
		double tick(double air);
		bool enabled() const { return membrane.enabled(); }
		void reset(); // at rest, on a body that has none

	private:
		PipeMembrane membrane;
		double at = 0.0, lead = 0.0, goal = 0.0; // m
		double share = 0.0, step = 0.0;			 // of it that is heard, and what a sample adds
		bool glued = false, fresh = true;		 // fresh: nothing of it has been heard yet
	};
}
