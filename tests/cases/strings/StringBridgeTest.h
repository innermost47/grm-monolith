// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	class StringBridgeTest final : public TestCase
	{
	public:
		const char *name() const override { return "StringBridge"; }
		bool run() override;
	};
}
