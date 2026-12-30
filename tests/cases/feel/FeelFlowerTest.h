// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What the flower of Feel draws, without a window: a petal is shaped by what shapes the answer, its figure swings only while it sounds,
	// and the line round it writes who strikes where the bar stands, then closes on itself.
	class FeelFlowerTest final : public TestCase
	{
	public:
		const char *name() const override { return "FeelFlower"; }
		bool run() override;
	};
}
