// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What vocal folds are made of, and how much of their muscle whoever sings draws in.
	struct FoldTissue
	{
		double coverShear = 500.0, bodyShear = 1000.0; // Pa (Titze & Story, JASA 112, 2002)
		double relaxed = 0.35, stretched = 0.14;	   // thyroarytenoid on the lowest notes, in a full chest voice, and on the highest (estimates)
		double mucosa = 1.0, ligament = 1.0;		   // the depth of those layers, against theirs
		double lowerDamping = 0.1, upperDamping = 0.6, bodyDamping = 0.1; // of critical (Story & Titze, JASA 97, 1995)
		double contact = 3.0;						   // of a spring: how hard an edge is to the other
	};
}
