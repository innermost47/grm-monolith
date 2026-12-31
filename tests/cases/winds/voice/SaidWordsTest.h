// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Whoever says words on the notes: each syllable at its time, its vowel on the beat, its end once the note is left; every consonant of the
	// table gives the voice back, for a man, a woman and a child; in tune, as loud as the singers of the other styles, and nothing allocated.
	class SaidWordsTest final : public TestCase
	{
	public:
		const char *name() const override { return "SaidWords"; }
		bool run() override;
	};
}
