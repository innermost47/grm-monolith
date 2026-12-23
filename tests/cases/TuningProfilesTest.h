// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The scales that come with the plugin are the published ones, and a sound of 0.6.4 gives its scale to every module.
	class TuningProfilesTest final : public TestCase
	{
	public:
		const char *name() const override { return "TuningProfiles"; }
		bool run() override;
	};
}
