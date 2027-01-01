// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What the body of someone who sings words is made of. One is a person; the rest may be nobody.
	struct VoiceFlesh
	{
		double larynx = 1.0;   // how wide the tube over the folds is, against theirs
		double throat = 1.0;   // and the throat above it
		double softness = 1.0; // how much the walls of the mouth give way, against a relaxed cheek
		double chest = 0.2;	   // 0 to 1, how much of what beats under the folds comes out by the ribs
		int pairs = 1;		   // of vocal folds, side by side
		double spread = 0.02;  // octaves, between one pair and the next
		double density = 1.0;  // of the folds, against flesh
		double damping = 1.0;  // how soon what they are made of stops ringing
		double hardness = 1.0; // of their edges, where they meet

		static constexpr int MOST_PAIRS = 4;
	};
}
