// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a track on a line draws of a step or of a note. A step says what its circle says on the open track: its strength by its
	// length, where it strikes by its height, how hard by its colour, and the tail of a note that stays or slides.
	struct GlanceMark
	{
		float from = 0.0f, to = 0.0f; // shares of the loop: its place, or as long as a note lasts
		float height = 0.0f;		  // 0 at the bottom
		float strength = 0.0f, hardness = 1.0f;
		float until = -1.0f;		  // where its tail ends, a share of the loop, below 0 for none
		float arrives = 0.0f;		  // the height it ends at
		bool struck = false;		  // it has no length of its own: its line is as long as it is strong

		bool operator==(const GlanceMark &o) const
		{
			return from == o.from && to == o.to && height == o.height && strength == o.strength && hardness == o.hardness && until == o.until && arrives == o.arrives && struck == o.struck;
		}
	};
}
