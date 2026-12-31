// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The breath and the lips written in a roll are those of whoever blows.
	class BreathCurveTest final : public TestCase
	{
	public:
		const char *name() const override { return "BreathCurve"; }
		bool run() override;
	};
}
