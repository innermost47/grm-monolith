// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/FeelConstants.hpp"

namespace instrument
{
	// How the accompanists answer, all of them alike. Times in seconds.
	struct FeelManner
	{
		double reaction = feel::REACTION;	// to reach a phrase that changes
		double afterglow = feel::MOMENTUM; // to lose half of the momentum, after a long climb
		double depth = 1.0;					// share of the energy that reaches the strokes
		bool restsOnDrone = true;			// with nobody to follow: the level of a drone, or the written nuance
		bool learns = true;					// the habits of whoever plays go on being learned
	};
}
