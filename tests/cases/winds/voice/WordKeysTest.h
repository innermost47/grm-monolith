// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Keys that sing a text: a key, a syllable, what ties two of them, and where a rest leads.
	class WordKeysTest final : public TestCase
	{
	public:
		const char *name() const override { return "WordKeys"; }
		bool run() override;
	};
}
