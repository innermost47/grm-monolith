// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Tied notes an octave apart or more: the breath leaps from one register to the other, through none of the notes in between.
	class WindLeapTest final : public TestCase
	{
	public:
		const char *name() const override { return "WindLeap"; }
		bool run() override;
	};
}
