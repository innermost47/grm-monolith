// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Words drawn by dice: tongues made as those of the world are, lines that rhyme on the notes they have, and verses that change as a loop turns.
	class SongDiceTest final : public TestCase
	{
	public:
		const char *name() const override { return "SongDice"; }
		bool run() override;
	};
}
