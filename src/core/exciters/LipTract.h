// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/topologies/VocalTractTopology.h"

namespace instrument
{
	// Parallel band-pass sections in the mouth feedback path. The integrators keep their state
	// when the tongue moves (Zavalishin, The Art of VA Filter Design, state-variable filter).
	class LipTract
	{
	public:
		void tune(double vowel, double rate);
		double push(double flow);

	private:
		static constexpr int count = VocalTractTopology::FORMANT_COUNT;
		double g[count]{}, loss[count]{}, inv[count]{}, band[count]{}, low[count]{};
		double lastVowel = -1.0, lastRate = 0.0;
	};
}
