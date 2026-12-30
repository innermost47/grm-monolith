// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Each string of an instrument is lit by its own sound: the one that is plucked, over the length that sounds.
	class StringLightTest final : public TestCase
	{
	public:
		const char *name() const override { return "StringLight"; }
		bool run() override;
	};
}
