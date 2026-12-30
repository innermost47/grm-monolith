// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The wheels of a keyboard on whoever blows with the lips: the tongue, the breath and the tension of a didgeridoo player.
	class LipWheelsTest final : public TestCase
	{
	public:
		const char *name() const override { return "LipWheels"; }
		bool run() override;
	};
}
