// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A kick drum: a hard beater's impact must be heard (energy above CLICK_HZ in the attack, from the head's
	// modes above the bank), a soft one must click less, and Loss at its maximum must damp the head as a
	// pillow-stuffed kick (fast decay).
	class KickImpactTest final : public TestCase
	{
	public:
		const char *name() const override { return "KickImpact"; }
		bool run() override;
	};
}
