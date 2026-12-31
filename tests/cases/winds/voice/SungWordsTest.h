// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Words written on notes: how they are read and kept, and when each of their sounds is heard.
	class SungWordsTest final : public TestCase
	{
	public:
		const char *name() const override { return "SungWords"; }
		bool run() override;
	};
}
