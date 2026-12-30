// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	class LiveLfoTest final : public TestCase
	{
	public:
		const char *name() const override { return "LiveLfo"; }
		bool run() override;
	};
}
