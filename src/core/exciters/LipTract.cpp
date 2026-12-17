// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/LipTract.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void LipTract::tune(double vowel, double rate)
	{
		if (lastVowel == vowel && lastRate == rate)
			return;
		lastRate = rate;
		lastVowel = vowel;
		double f[count];
		VocalTractTopology::formants(vowel, VocalTractTopology::REFERENCE_LENGTH, f);
		for (int k = 0; k < count; ++k)
		{
			g[k] = std::tan(PI * std::min(f[k] / rate, MODE_NYQUIST_RATIO));
			loss[k] = VocalTractTopology::bandwidthHz(f[k]) / f[k];
			inv[k] = 1.0 / (1.0 + g[k] * (g[k] + loss[k]));
		}
	}

	double LipTract::push(double flow)
	{
		double pressure = 0.0;
		for (int k = 0; k < count; ++k)
		{
			const double b = (band[k] + g[k] * (flow - low[k])) * inv[k];
			band[k] = 2.0 * b - band[k];
			low[k] += 2.0 * g[k] * b;
			pressure += loss[k] * b;
		}
		return pressure;
	}
}
