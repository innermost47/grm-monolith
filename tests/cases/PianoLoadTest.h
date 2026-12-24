// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Ten notes of a piano that ring on together, in time on every body. It measures time: run it alone.
	class PianoLoadTest final : public TestCase
	{
	public:
		const char *name() const override { return "PianoLoad"; }
		bool run() override;
	};
}
