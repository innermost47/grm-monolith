// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What a voice is made of: every body, real or not, is heard and stays within bounds, and more folds come and go without a jump.
	class VoiceFleshTest final : public TestCase
	{
	public:
		const char *name() const override { return "VoiceFlesh"; }
		bool run() override;
	};
}
