// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Typed words read as French and as English: what is heard, where it is cut, what an artist has set that stays, and what a project keeps.
	class SpellingTest final : public TestCase
	{
	public:
		const char *name() const override { return "Spelling"; }
		bool run() override;
	};
}
