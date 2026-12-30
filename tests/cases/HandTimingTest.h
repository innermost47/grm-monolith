// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The strokes of a musician land beside the grid, the way of the artist who leads, and never by lot.
	class HandTimingTest : public TestCase
	{
	public:
		const char *name() const override { return "HandTiming"; }
		bool run() override;
	};
}
