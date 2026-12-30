// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A folder is a subject one can read through. Past forty files it is several: each gets a folder of its own (see the README).
	class FoldersTest : public TestCase
	{
	public:
		const char *name() const override { return "Folders"; }
		bool run() override;
	};
}
