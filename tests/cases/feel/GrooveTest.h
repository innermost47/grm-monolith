// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A rhythm that a drummer could play: a base that comes back, ornaments that come and go in one order, room for a head that rings, two
	// hands, three for two on any grid, in any meter and at any tempo.
	class GrooveTest : public TestCase
	{
	public:
		const char *name() const override { return "Groove"; }
		bool run() override;
	};
}
