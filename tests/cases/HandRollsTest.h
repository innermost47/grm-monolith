// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Rolls: where they fall, how fast, how they grow, and when a hand has no room for one.
	class HandRollsTest : public TestCase
	{
	public:
		const char *name() const override { return "HandRolls"; }
		bool run() override;
	};
}
