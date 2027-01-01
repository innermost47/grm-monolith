// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How typed words are read. Letters: each says what it most often says around the world. The others know the habits of a spelling.
	enum class Spelling { Letters, French, English, Count }; // saved
	inline constexpr const char *SPELLING_NAMES[static_cast<int>(Spelling::Count)] = {"Any letters", "French", "English"};
}
