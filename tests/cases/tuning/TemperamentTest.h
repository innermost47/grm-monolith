// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Each note of the scale tuned in commas: keys, held notes, sequencer and sympathetic strings.
	class TemperamentTest final : public TestCase
	{
	public:
		const char *name() const override { return "Temperament"; }
		bool run() override;
	};
}
