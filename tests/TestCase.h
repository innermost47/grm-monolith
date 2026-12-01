// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace grmtest
{
	// A self-contained check that prints its own diagnostics and reports pass/fail.
	class TestCase
	{
	public:
		virtual ~TestCase() = default;
		virtual const char *name() const = 0;
		virtual bool run() = 0;
	};
}
