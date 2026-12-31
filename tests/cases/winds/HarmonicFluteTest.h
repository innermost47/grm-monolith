// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A pipe without a hole: each key takes the nearest of its harmonics, and the breath alone goes from one to the next.
	class HarmonicFluteTest final : public TestCase
	{
	public:
		const char *name() const override { return "HarmonicFlute"; }
		bool run() override;
	};
}
