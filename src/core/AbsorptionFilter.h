// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "core/OnePoleLowpass.h"
#include "models/BiquadCoefficients.hpp"

namespace instrument
{
	// The frequency-dependent loss of one room line: a one-pole low-pass (unity at DC) then a cascade of ROOM_EQ_SECTIONS
	// biquads (direct form I, robust when its coefficients change while it runs). Coefficients are read at each
	// call, never copied.
	class AbsorptionFilter
	{
	public:
		using Sections = BiquadCoefficients[ROOM_EQ_SECTIONS];

		void reset();
		double process(double x, double pole, const Sections &sections);

		// The one-pole low-pass's magnitude in dB.
		static double lowpassDb(double pole, double frequency, double sampleRate);
		// The whole filter's magnitude in dB.
		static double responseDb(double pole, const Sections &sections, double frequency, double sampleRate);

	private:
		OnePoleLowpass lowpass;
		double x1[ROOM_EQ_SECTIONS] = {}, x2[ROOM_EQ_SECTIONS] = {};
		double y1[ROOM_EQ_SECTIONS] = {}, y2[ROOM_EQ_SECTIONS] = {};
	};
}
