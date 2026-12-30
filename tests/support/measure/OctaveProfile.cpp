// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/measure/OctaveProfile.h"
#include <algorithm>
#include <cmath>
#include "support/measure/BandEnergy.h"

namespace grmtest
{
	namespace
	{
		// Octave band edges (Hz): the bands centred on 63 Hz to 8 kHz, then everything above 11.3 kHz.
		constexpr double EDGES[] = {44.0, 88.0, 177.0, 354.0, 707.0, 1414.0, 2828.0, 5657.0, 11314.0};
		constexpr double FLOOR = 1e-30;
		// A band more than this far below the loudest one carries no audible part of the sound.
		constexpr double AUDIBLE_RANGE_DB = 40.0;

		double power(double db) { return std::pow(10.0, db / 10.0); }
	}

	OctaveProfile::OctaveProfile(const std::vector<float> &samples, double sampleRate, std::size_t firstFrame, std::size_t lastFrame)
	{
		total = BandEnergy::totalDb(samples, firstFrame, lastFrame);
		std::vector<double> above;
		for (double edge : EDGES)
			above.push_back(power(BandEnergy::db(samples, sampleRate, BandEnergy::Band::Above, edge, firstFrame, lastFrame)));
		for (std::size_t b = 0; b < above.size(); ++b)
		{
			const double next = b + 1 < above.size() ? above[b + 1] : 0.0;
			bands.push_back(10.0 * std::log10(std::max(above[b] - next, 0.0) + FLOOR));
		}
	}

	double OctaveProfile::difference(const OctaveProfile &a, const OctaveProfile &b)
	{
		const double levelChange = b.total - a.total;
		const double loudest = std::max(*std::max_element(a.bands.begin(), a.bands.end()), *std::max_element(b.bands.begin(), b.bands.end()));
		double sum = 0.0;
		int count = 0;
		for (std::size_t i = 0; i < a.bands.size(); ++i)
		{
			if (std::max(a.bands[i], b.bands[i]) < loudest - AUDIBLE_RANGE_DB)
				continue;
			// A band that falls out of the audible range counts as the range's floor, not as silence.
			const double floor = loudest - AUDIBLE_RANGE_DB;
			const double change = std::max(b.bands[i], floor) - std::max(a.bands[i], floor) - levelChange;
			sum += change * change;
			++count;
		}
		const double shapeChange = count > 0 ? std::sqrt(sum / count) : 0.0;
		return std::max(std::abs(levelChange), shapeChange);
	}
}
