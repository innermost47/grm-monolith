// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What makes a voice come forward: a tongue and a palate that the breath beats by itself, a wheel that goes from calm to a growl while the key
	// gives the breath, a hand that beats time, the end of a sentence that falls.
	class VoiceForwardTest final : public TestCase
	{
	public:
		const char *name() const override { return "VoiceForward"; }
		bool run() override;
	};
}
