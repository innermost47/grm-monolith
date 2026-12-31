// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/BodyModuleParams.hpp"
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	// Writes the breaths a phrase is missing where they are the least heard: in a rest too short for them, or at the end of the longest
	// notes, sooner on a bar. Those the artist has written stay.
	class BreathFinder
	{
	public:
		static int place(Phrase &phrase, const BodyModuleParams &sound, double bar, double seconds); // how many it wrote

	private:
		struct Place
		{
			BreathMark mark;
			double worth = -1.0; // below 0 when there is none
		};
		// The best end of a note `before` which to breathe, once some time has passed since the `last` breath.
		static Place atAnEnd(const Phrase &phrase, double before, double last, double bar, double seconds);
		static constexpr int MOST = 400;
		static constexpr double OF_NOTE = 0.6;	 // of the note it cuts, at most
		static constexpr double SINCE = 1.0;	 // s, between two of them
	};
}
