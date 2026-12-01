// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Feeds the solver every parameter at its bounds and at pathological values (0, NaN, +/-inf, huge).
	// The solver must never throw; it either rejects the input and leaves the previous model untouched,
	// or produces a model the engine renders without any non-finite sample.
	class SolverRobustnessTest final : public TestCase
	{
	public:
		const char *name() const override { return "SolverRobustness"; }
		bool run() override;
	};
}
