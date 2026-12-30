// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Every exciter on its natural body: self-sustained ones speak at the body's pitch and stop on release,
	// the voice shows its formants, the shaker rattles and dies away, strikes and plucks do not depend on the
	// sample rate.
	class ExciterTest final : public TestCase
	{
	public:
		const char *name() const override { return "Exciter"; }
		bool run() override;
	};
}
