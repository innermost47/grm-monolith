// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/speech/SpeltWord.hpp"

namespace instrument
{
	// English as it is sung: the commonest words by heart, rules for the others. From what Claude knows of it: a first reading, that the artist corrects sound by sound.
	class EnglishSpelling
	{
	public:
		static void read(std::vector<SpeltWord> &line);

	private:
		static std::vector<SpeltPiece> word(const std::string &letters);
	};
}
