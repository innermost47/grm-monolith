// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Multiple outputs: each module's stem carries that module only (a silent module gives a silent stem), stems
	// never reach full scale, and enabling stems leaves the main mix exactly as it was.
	class MultiOutputTest final : public TestCase
	{
	public:
		const char *name() const override { return "MultiOutput"; }
		bool run() override;
	};
}
