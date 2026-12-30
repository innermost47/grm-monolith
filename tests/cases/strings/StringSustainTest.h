// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// How long the strings of a sitar ring: what their metal loses, the curve that each parda meets, and how the engine follows
	// a string that wraps on it.
	class StringSustainTest final : public TestCase
	{
	public:
		const char *name() const override { return "StringSustain"; }
		bool run() override;
	};
}
