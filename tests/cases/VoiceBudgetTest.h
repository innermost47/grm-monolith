// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Notes that ring share the time there is to compute them: what one costs, and which one gives way.
	class VoiceBudgetTest final : public TestCase
	{
	public:
		const char *name() const override { return "VoiceBudget"; }
		bool run() override;
	};
}
