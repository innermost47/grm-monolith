// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Lungs, throat, mouth and lips on a bore: the drone plays the note of the key, the organs of the mouth are heard in it,
	// a toot jumps to the next resonance and comes back, a voice sung into the mouth beats with it, the cheeks carry it over
	// a breath, and the sounds saved before the mouth had organs keep one.
	class DidjeridooTest final : public TestCase
	{
	public:
		const char *name() const override { return "Didjeridoo"; }
		bool run() override;
	};
}
