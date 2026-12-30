// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The update check compares versions whatever their form ("v0.3.0", "0.2", "0.3.0-beta") and reads GitHub's
	// answer: its tag and the release page, nothing for an answer without a tag (no release, an error page).
	class ReleaseVersionTest final : public TestCase
	{
	public:
		const char *name() const override { return "ReleaseVersion"; }
		bool run() override;
	};
}
