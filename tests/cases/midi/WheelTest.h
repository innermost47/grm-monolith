// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The pitch wheel and the modulation wheel on held notes, on every kind of body.
	class WheelTest final : public TestCase
	{
	public:
		const char *name() const override { return "Wheel"; }
		bool run() override;
	};
}
