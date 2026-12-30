// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// From one note of a flute to the next in the same breath: fingers on holes, fast or one after the other, and never a synthesizer.
	class FingerSlideTest final : public TestCase
	{
	public:
		const char *name() const override { return "FingerSlide"; }
		bool run() override;
	};
}
