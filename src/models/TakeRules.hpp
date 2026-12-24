// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/Quantize.hpp"

namespace instrument
{
	// How a take writes what the keys play over what a track had.
	struct TakeRules
	{
		bool rewrites = false; // a bar where the hands play starts from nothing, once a turn; else its notes stay
		bool strokes = false;  // of a drum: they ring side by side, whatever the phrase says
		double bar = 4.0;	   // quarter notes
		Quantize grid;		   // given to a phrase that has none; off, it stays as played
	};
}
