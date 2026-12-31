// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Where whoever blows breathes in, as a comma over the notes: what sounds there is cut. Quarter notes.
	struct BreathMark
	{
		double start = 0.0, length = 0.0;
		double end() const { return start + length; }
		bool operator==(const BreathMark &other) const { return start == other.start && length == other.length; }
	};
}
