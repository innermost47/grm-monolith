// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/speech/SungWord.hpp"
#include "models/speech/Tongue.hpp"

namespace instrument
{
	// How the words of a drawn tongue are written: the letters WordReader reads back as the same sounds, or their signs where no letter does.
	class TongueSpelling
	{
	public:
		static std::string spell(const Syllable &said);
		static std::vector<SungWord> of(const Tongue::Word &word);
	};
}
