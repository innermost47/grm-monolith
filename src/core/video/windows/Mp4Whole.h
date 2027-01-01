// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <filesystem>

namespace instrument
{
	// A film is written piece by piece, so that none of it is lost; once it ends, its pieces are put in one table, as every editor and
	// every site reads it. Nothing is encoded again.
	class Mp4Whole
	{
	public:
		static bool make(const std::filesystem::path &film); // false: it stays as it was, in pieces, and still plays
	};
}
