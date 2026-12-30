// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// How an accompanist comes in: with the figure that he has just heard, growing towards the first beat, in any meter.
	class LiveEntryTest : public TestCase
	{
	public:
		const char *name() const override { return "LiveEntry"; }
		bool run() override;
	};
}
