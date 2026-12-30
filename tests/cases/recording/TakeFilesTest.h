// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A take is written while it is played, whole and to the sample; its file can be read at any moment, bears a name every system
	// takes and replaces no other. Played back, it comes and leaves without a jump.
	class TakeFilesTest final : public TestCase
	{
	public:
		const char *name() const override { return "TakeFiles"; }
		bool run() override;
	};
}
