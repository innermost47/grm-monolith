// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Twenty-one strings on movable bridges: tensions, wound strings, and the left hand that presses them.
	class GuzhengTest final : public TestCase
	{
	public:
		const char *name() const override { return "Guzheng"; }
		bool run() override;
	};
}
