// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/BiquadCoefficients.hpp"

namespace instrument
{
	// The response of one path's frequency-dependent loss, as AbsorptionBank plays it: a one-pole low-pass (unity at DC)
	// then a cascade of ROOM_EQ_SECTIONS biquads.
	class AbsorptionFilter
	{
	public:
		using Sections = BiquadCoefficients[ROOM_EQ_SECTIONS];

		// The one-pole low-pass's magnitude in dB.
		static double lowpassDb(double pole, double frequency, double sampleRate);
		// The whole filter's magnitude in dB.
		static double responseDb(double pole, const Sections &sections, double frequency, double sampleRate);
	};
}
