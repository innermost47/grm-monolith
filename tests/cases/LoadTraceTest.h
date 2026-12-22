// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The load trace names every late block and sums the others up.
	class LoadTraceTest final : public TestCase
	{
	public:
		const char *name() const override { return "LoadTrace"; }
		bool run() override;
	};
}
