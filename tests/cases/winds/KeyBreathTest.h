// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Every key sounds, whatever the player of a wind instrument or the singer was doing with their breath (BREATH-SWALLOWS).
	class KeyBreathTest final : public TestCase
	{
	public:
		const char *name() const override { return "KeyBreath"; }
		bool run() override;
	};
}
