// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A loop as its dial shows it: how many parts it has, the ones in sight and where it stands, all from 0 to 1 round it.
	struct LoopFace
	{
		int parts = 1;			  // cut in the ring; none: no loop at all
		int bar = 1, bars = 1;	  // told in the middle
		double from = 0.0, to = 1.0; // in sight
		double at = -1.0;		  // playing; negative at rest

		bool operator==(const LoopFace &o) const { return parts == o.parts && bar == o.bar && bars == o.bars && from == o.from && to == o.to && at == o.at; }
	};
}
