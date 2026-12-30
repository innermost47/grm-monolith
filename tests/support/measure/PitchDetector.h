// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>

namespace grmtest
{
	// Fundamental frequency by normalised autocorrelation, searched within an octave around an expected pitch.
	class PitchDetector
	{
	public:
		static double detect(const std::vector<double> &signal, double sampleRate, double expected);
	};
}
