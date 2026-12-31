// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The reed instruments: in tune, quick to speak, each with the harmonics of its pipe and of its reed.
	class ReedInstrumentsTest final : public TestCase
	{
	public:
		const char *name() const override { return "ReedInstruments"; }
		bool run() override;
	};
}
