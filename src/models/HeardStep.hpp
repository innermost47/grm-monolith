// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What another track plays on a step: whether it strikes there, and the notes that ring, one bit for each of the twelve.
	struct HeardStep
	{
		bool struck = false;
		unsigned notes = 0;

		bool operator==(const HeardStep &o) const { return struck == o.struck && notes == o.notes; }
		bool operator!=(const HeardStep &o) const { return !(*this == o); }
	};
}
