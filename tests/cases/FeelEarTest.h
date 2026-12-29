// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What Feel hears of each musician who may plug in: notes over a drone, a bass line, a voice that swells,
	// breath, a filter that closes. Every note played is a stroke, nothing else is.
	class FeelEarTest final : public TestCase
	{
	public:
		const char *name() const override { return "FeelEar"; }
		bool run() override;
	};
}
