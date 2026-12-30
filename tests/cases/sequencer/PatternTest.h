// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The patterns of a track (SCENES): eight of them in every scene, each with its steps or its phrase, its bars and its curves. One
	// that is chosen comes at the next bar, from its first step, while the other tracks go on. Playing never makes room for one. A
	// session keeps those that are written and the ones that are chosen; one from before them opens as it was.
	class PatternTest final : public TestCase
	{
	public:
		const char *name() const override { return "Pattern"; }
		bool run() override;
	};
}
