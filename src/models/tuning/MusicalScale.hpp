// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The notes a melody is made of, counted from its root, and where it stands in the list.
	struct MusicalScale
	{
		std::string name;	   // in the list, and in a session
		std::string shortName; // on a button
		std::string family;	   // the list groups them
		unsigned notes = 1u;   // one bit for each semitone above the root

		bool has(int semitones) const { return (notes >> ((semitones % OCTAVE_SEMITONES + OCTAVE_SEMITONES) % OCTAVE_SEMITONES) & 1u) != 0; }
		int count() const
		{
			int found = 0;
			for (int i = 0; i < OCTAVE_SEMITONES; ++i)
				found += has(i) ? 1 : 0;
			return found;
		}
	};
}
