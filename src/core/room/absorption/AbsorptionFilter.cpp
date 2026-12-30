// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/room/absorption/AbsorptionFilter.h"
#include <cmath>
#include "core/room/GraphicEqualizerDesign.h"

namespace instrument
{
	double AbsorptionFilter::lowpassDb(double pole, double frequency, double sampleRate)
	{
		const double w = 2.0 * PI * frequency / sampleRate;
		const double power = (1.0 - pole) * (1.0 - pole) / (1.0 - 2.0 * pole * std::cos(w) + pole * pole);
		return 10.0 * std::log10(power);
	}

	double AbsorptionFilter::responseDb(double pole, const Sections &sections, double frequency, double sampleRate)
	{
		return lowpassDb(pole, frequency, sampleRate) + GraphicEqualizerDesign::responseDb(sections, frequency, sampleRate);
	}
}
