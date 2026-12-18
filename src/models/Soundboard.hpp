// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/SoundboardConstants.hpp"

namespace instrument
{
	// Frequencies in Hz, amplitude loss in inverse seconds, port in kg^(-1/2).
	struct Soundboard
	{
		double frequency[board::CAPACITY]{};
		double loss[board::CAPACITY]{};
		double port[board::CAPACITY]{};
		double pressure[board::CAPACITY]{}; // Pa per unit normalized acceleration
		double closedGain = 1.0, corner = 0.0;
		int count = 0;
		int plateCount = 0;
	};
}
