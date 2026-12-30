// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A shaker's grains strike the shell with smooth contacts, not steps: the exciter's force carries little
	// energy above HISS_HZ (its level in a patch is LevelCalibration's). The grains keep hitting at their own
	// rate as a shake fades (Cook, PhISEM): a fading shake gets softer, it does not thin out into isolated clicks.
	class ShakerTest final : public TestCase
	{
	public:
		const char *name() const override { return "Shaker"; }
		bool run() override;

	private:
		static bool hitsKeepTheirRate();
		static bool contactsAreSmooth();
		static bool shakesFollowTheTempo();
		static bool oneShakePerNote();
		static bool notesDiffer();
	};
}
