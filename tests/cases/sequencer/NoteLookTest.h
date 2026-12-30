// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A note of a phrase is drawn as it sounds: how fast it dies away, how hard it is driven, where its pitch goes.
	class NoteLookTest final : public TestCase
	{
	public:
		const char *name() const override { return "NoteLook"; }
		bool run() override;
	};
}
