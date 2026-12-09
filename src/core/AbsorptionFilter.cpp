// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/AbsorptionFilter.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/GraphicEqualizerDesign.h"

namespace instrument
{
	void AbsorptionFilter::reset()
	{
		lowpassState = 0.0;
		std::fill(std::begin(x1), std::end(x1), 0.0);
		std::fill(std::begin(x2), std::end(x2), 0.0);
		std::fill(std::begin(y1), std::end(y1), 0.0);
		std::fill(std::begin(y2), std::end(y2), 0.0);
	}

	double AbsorptionFilter::process(double x, double pole, const Sections &sections)
	{
		lowpassState = (1.0 - pole) * x + pole * lowpassState;
		x = lowpassState;
		for (int b = 0; b < ROOM_EQ_SECTIONS; ++b)
		{
			const auto &c = sections[b];
			const double y = c.b0 * x + c.b1 * x1[b] + c.b2 * x2[b] - c.a1 * y1[b] - c.a2 * y2[b];
			x2[b] = x1[b];
			x1[b] = x;
			y2[b] = y1[b];
			y1[b] = y;
			x = y;
		}
		return x;
	}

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
