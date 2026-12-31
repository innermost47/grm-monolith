// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/SpokenSound.hpp"

namespace instrument
{
	// All the sounds a mouth here knows how to make.
	class SpokenSounds
	{
	public:
		static int count();
		static const SpokenSound &at(int sound);
		static int find(const char *symbol); // one sign of the phonetic alphabet, or -1. Signs are what a session keeps, never a number
	};
}
