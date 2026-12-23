// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The bodies under the strings: the modes their solver finds, and what a bridge gives them.
	class StringBodyTest final : public TestCase
	{
	public:
		const char *name() const override { return "StringBody"; }
		bool run() override;
	};
}
