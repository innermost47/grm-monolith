// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Loading another preset while notes ring: the old instrument fades out instead of being computed for minutes
	// as a body it never was, and an engine where nothing sounds costs almost nothing (reported on KVR).
	class PresetSwitchTest final : public TestCase
	{
	public:
		const char *name() const override { return "PresetSwitch"; }
		bool run() override;
	};
}
