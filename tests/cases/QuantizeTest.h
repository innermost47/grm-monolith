// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What was played goes to a grid, as far as asked, and always comes back as it was played.
	class QuantizeTest : public TestCase
	{
	public:
		const char *name() const override { return "Quantize"; }
		bool run() override;
	};
}
