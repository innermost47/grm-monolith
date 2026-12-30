// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What Feel adds round what is written: between its strokes, in any meter, by both hands, whatever the size of the blocks, without
	// ever asking the system for memory.
	class LiveStrokesTest : public TestCase
	{
	public:
		const char *name() const override { return "LiveStrokes"; }
		bool run() override;
	};
}
