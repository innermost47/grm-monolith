// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The stages drawn behind a written breath are those the pipe climbs.
	class BreathStagesTest final : public TestCase
	{
	public:
		const char *name() const override { return "BreathStages"; }
		bool run() override;
	};
}
