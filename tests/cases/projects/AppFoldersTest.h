// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The plugin changed its name: what was kept under the former one is found under the new one, once, and nothing is lost on
	// either side.
	class AppFoldersTest final : public TestCase
	{
	public:
		const char *name() const override { return "AppFolders"; }
		bool run() override;
	};
}
