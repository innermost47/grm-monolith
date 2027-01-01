// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What the keys of a mouth say, written down as syllables on notes: each gesture of the hands, by the real keys.
	class MouthTakeTest final : public TestCase
	{
	public:
		const char *name() const override { return "MouthTake"; }
		bool run() override;
	};
}
