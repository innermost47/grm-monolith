// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The Tract Length of a voice from one end of its knob to the other, through the whole engine: whoever sings is heard all the way, and never
	// silences the others.
	class TractLengthTest final : public TestCase
	{
	public:
		const char *name() const override { return "TractLength"; }
		bool run() override;
	};
}
