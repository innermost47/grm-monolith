// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One full-length wire. Either tension or diameter and reference material
	// are known. Frequencies are ideal targets in Hz, other quantities in SI.
	struct OpenString
	{
		double hz, length, tension;
		double diameter = 0.0;
		int material = 0;
		double core = 0.0; // the steel that bends inside a wound string, 0 for a plain one
	};
}
