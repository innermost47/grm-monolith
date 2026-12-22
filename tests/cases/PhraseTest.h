// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Phrases: notes and curves on the song's time line. The same musical position gives the same sound whatever
	// the block size, the seek or the loop turn; a drone goes through its loop; a session keeps them.
	class PhraseTest final : public TestCase
	{
	public:
		const char *name() const override { return "Phrase"; }
		bool run() override;
	};
}
