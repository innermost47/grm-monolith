// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include "models/speech/Tongue.hpp"

namespace instrument
{
	// A tongue drawn from what the world's languages do: which sounds, how syllables are built, where words are struck. It has no country.
	class TongueMaker
	{
	public:
		static Tongue draw(std::uint32_t seed);
		static Tongue::Sounds soundsOf(const char *signs); // "t sh"
	};
}
