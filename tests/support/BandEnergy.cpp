// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/BandEnergy.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr double FLOOR = 1e-30;

		std::size_t endFrame(const std::vector<float> &samples, std::size_t lastFrame)
		{
			const std::size_t frames = samples.size() / 2;
			return lastFrame == 0 ? frames : std::min(lastFrame, frames);
		}
	}

	double BandEnergy::spectrumDb(const std::vector<float> &out, double rate, double start, double duration, double low, double high)
	{
		const int first = static_cast<int>(start * rate);
		const int length = static_cast<int>(duration * rate);
		if (first < 0 || length <= 0 || static_cast<std::size_t>(first + length) > out.size() / 2)
			return 10.0 * std::log10(FLOOR);
		double power = 0.0;
		for (int bin = static_cast<int>(std::ceil(low * length / rate));
			 bin * rate < high * length; ++bin)
		{
			const double coefficient = 2.0 * std::cos(2.0 * instrument::PI * bin / length);
			double prev = 0.0, older = 0.0;
			for (int i = 0; i < length; ++i)
			{
				const double x = out[2 * (first + i)] * (1.0 - std::cos(2.0 * instrument::PI * i / length));
				const double next = x + coefficient * prev - older;
				older = prev;
				prev = next;
			}
			power += prev * prev + older * older - coefficient * prev * older;
		}
		return 20.0 * std::log10(std::sqrt(2.0 * std::max(power, 0.0) / 1.5) / length + 1e-12);
	}

	double BandEnergy::db(const std::vector<float> &samples, double sampleRate, Band band, double cutoffHz,
						  std::size_t firstFrame, std::size_t lastFrame)
	{
		const double w0 = 2.0 * instrument::PI * cutoffHz / sampleRate;
		const double alpha = std::sin(w0) / (2.0 * (1.0 / instrument::SQRT2));
		const double cosw = std::cos(w0);
		const double a0 = 1.0 + alpha;
		const double sign = band == Band::Below ? 1.0 : -1.0;
		const double b0 = (1.0 - sign * cosw) / 2.0 / a0, b1 = sign * (1.0 - sign * cosw) / a0, b2 = b0;
		const double a1 = -2.0 * cosw / a0, a2 = (1.0 - alpha) / a0;

		double z[2][2][2] = {};
		double energy = 0.0;
		const std::size_t last = endFrame(samples, lastFrame);
		for (std::size_t f = 0; f < last; ++f)
		{
			for (int ch = 0; ch < 2; ++ch)
			{
				double x = samples[f * 2 + ch];
				for (int stage = 0; stage < 2; ++stage)
				{
					auto &s = z[ch][stage];
					const double y = b0 * x + s[0];
					s[0] = b1 * x - a1 * y + s[1];
					s[1] = b2 * x - a2 * y;
					x = y;
				}
				if (f >= firstFrame)
					energy += x * x;
			}
		}
		return 10.0 * std::log10(energy + FLOOR);
	}

	double BandEnergy::totalDb(const std::vector<float> &samples, std::size_t firstFrame, std::size_t lastFrame)
	{
		double energy = 0.0;
		const std::size_t last = endFrame(samples, lastFrame);
		for (std::size_t f = firstFrame; f < last; ++f)
			energy += static_cast<double>(samples[f * 2]) * samples[f * 2] + static_cast<double>(samples[f * 2 + 1]) * samples[f * 2 + 1];
		return 10.0 * std::log10(energy + FLOOR);
	}
}
