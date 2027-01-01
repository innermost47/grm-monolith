// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/speech/SpeltWord.hpp"

namespace instrument
{
	// French: silent ends, vowels through the nose, and the consonants that one word lends to the next. From what Claude knows of it: a first reading, that the artist corrects sound by sound.
	class FrenchSpelling
	{
	public:
		static void read(std::vector<SpeltWord> &line);
	};
}
