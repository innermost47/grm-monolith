// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The on/off switch of a module: off must render exactly as a module without a body, and a sound that does not
	// know the switch must play as before.
	class ModulePowerTest final : public TestCase
	{
	public:
		const char *name() const override { return "ModulePower"; }
		bool run() override;
	};
}
