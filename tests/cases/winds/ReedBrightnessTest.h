// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The lips give a reed more room, with the wheel: its harmonics stand out, at the same note and nearly the same strength.
	class ReedBrightnessTest final : public TestCase
	{
	public:
		const char *name() const override { return "ReedBrightness"; }
		bool run() override;
	};
}
