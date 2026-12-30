// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// One musician for several modules: who plays what, drums that find each other, one rhythm under two hands, one energy.
	class PlayersTest final : public TestCase
	{
	public:
		const char *name() const override { return "Players"; }
		bool run() override;
	};
}
