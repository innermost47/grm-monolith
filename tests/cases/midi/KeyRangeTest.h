// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Splits: the keys that play a module, and the octave they sound.
	class KeyRangeTest final : public TestCase
	{
	public:
		const char *name() const override { return "KeyRange"; }
		bool run() override;
	};
}
