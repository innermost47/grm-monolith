// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The breath of a flute under the hands of a keyboard, its lips and its vibrato; any flute made again from another; older sounds.
	class BreathPlayTest final : public TestCase
	{
	public:
		const char *name() const override { return "BreathPlay"; }
		bool run() override;
	};
}
