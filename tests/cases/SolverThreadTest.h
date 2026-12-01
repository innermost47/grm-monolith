// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Drives the real SolverThread with an in-memory parameter source and checks that it
	// re-solves on sample-rate and parameter changes, and keeps the last valid model on failure.
	class SolverThreadTest final : public TestCase
	{
	public:
		const char *name() const override { return "SolverThread"; }
		bool run() override;
	};
}
