// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Words are not chewed: low or high, soft or loud, a vowel is as strong after a consonant as it is alone, and the nose is shut on every vowel
	// that is not nasal, until the artist opens it.
	class ClearWordsTest final : public TestCase
	{
	public:
		const char *name() const override { return "ClearWords"; }
		bool run() override;
	};
}
