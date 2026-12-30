// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The master stage never reaches full scale whatever the input, is transparent at moderate levels and
	// adds warm even harmonics when pushed.
	class OutputStageTest final : public TestCase
	{
	public:
		const char *name() const override { return "OutputStage"; }
		bool run() override;
	};
}
