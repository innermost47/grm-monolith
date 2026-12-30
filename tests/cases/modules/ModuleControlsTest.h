// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A module's knobs are named for what they set on the exciter (a bow's pressure and speed, a shaker's grains),
	// an LFO target is named as the knob it moves, and every name the knobs and targets can take has its icon.
	class ModuleControlsTest final : public TestCase
	{
	public:
		const char *name() const override { return "ModuleControls"; }
		bool run() override;
	};
}
