// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"
#include "core/DidjConstants.hpp"
#include "models/LipGesture.hpp"

namespace instrument
{
	// Reduced harmonic balance at the bell. No free oscillator: the first
	// bore mode supplies phase, amplitude, attacks and decay.
	class DidjRadiation
	{
	public:
		DidjRadiation()
		{
			(void)profiles();
			(void)dispersion();
		}

		void reset()
		{
			band = low = 0.0;
			active = false;
		}

		// Sets the tracked drone and the level of each radiated harmonic for this mouth.
		void tune(double frequency, double rate, const LipGesture &lips);

		double tick(double velocity)
		{
			// Trapezoidal resonator. Band and integrated band are in quadrature.
			const double b = (band + g * (velocity - low)) * inv;
			const double l = low + g * b;
			band = 2.0 * b - band;
			low = 2.0 * l - low;
			const double magnitude = std::sqrt(b * b + l * l);
			if (!(magnitude > 0.0))
				return 0.0;

			const auto &phase = dispersion();
			const double x = std::clamp(b / magnitude, -1.0, 1.0);
			double prev = 1.0, now = x, output = 0.0;
			double prevSine = 0.0, sine = l / magnitude;
			// Chebyshev recurrences yield cos and sin(n phase) without accumulating phase error.
			for (int n = 2; n < limit; ++n)
			{
				const double next = 2.0 * x * now - prev;
				const double nextSine = 2.0 * x * sine - prevSine;
				prev = now;
				now = next;
				prevSine = sine;
				sine = nextSine;
				if (n < didj::FIRST)
					continue;
				const int k = n - didj::FIRST;
				gains[k] += step * (targets[k] - gains[k]);
				output += (now * phase.cosine[k] + sine * phase.sine[k]) * gains[k] * std::min(1.0, limit - n);
			}
			return output * magnitude / didj::TRACKER_QUALITY;
		}

		bool enabled() const { return active; }

	private:
		struct Dispersion
		{
			didj::Spectrum cosine, sine;
		};
		static double levelDb(std::size_t profile, int order);
		static const didj::Profiles &profiles();
		static const Dispersion &dispersion();

		bool active = false;
		double g = 0.0, inv = 0.0, band = 0.0, low = 0.0;
		double step = 0.0, limit = 0.0;
		didj::Spectrum gains{}, targets{};
		LipGesture tuned;
		double tunedFrequency = 0.0;
	};
}
