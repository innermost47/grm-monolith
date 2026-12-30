// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/measure/ExactSpectrum.h"
#include <cmath>
#include <complex>
#include "core/engine/CoreConstants.hpp"

namespace grmtest
{
	namespace
	{
		using Line = std::vector<std::complex<double>>;

		// In place, for a power of two; `sign` 1 comes back, without the scale.
		void transform(Line &x, double sign)
		{
			const std::size_t n = x.size();
			for (std::size_t i = 1, j = 0; i < n; ++i)
			{
				std::size_t bit = n >> 1;
				for (; j & bit; bit >>= 1)
					j ^= bit;
				j ^= bit;
				if (i < j)
					std::swap(x[i], x[j]);
			}
			for (std::size_t half = 1; half < n; half *= 2)
			{
				Line turn(half);
				for (std::size_t k = 0; k < half; ++k)
					turn[k] = std::polar(1.0, sign * instrument::PI * static_cast<double>(k) / static_cast<double>(half));
				for (std::size_t from = 0; from < n; from += 2 * half)
					for (std::size_t k = 0; k < half; ++k)
					{
						const auto odd = x[from + k + half] * turn[k];
						x[from + k + half] = x[from + k] - odd;
						x[from + k] += odd;
					}
			}
		}
	}

	std::vector<double> ExactSpectrum::power(const std::vector<double> &signal)
	{
		const std::size_t length = signal.size();
		std::size_t n = 1;
		while (n < 2 * length)
			n *= 2;
		Line chirp(length), folded(n), kernel(n);
		for (std::size_t i = 0; i < length; ++i)
		{
			// The square is taken modulo two lengths, where the chirp repeats: the angle stays exact.
			chirp[i] = std::polar(1.0, -instrument::PI * static_cast<double>((i * i) % (2 * length)) / static_cast<double>(length));
			folded[i] = signal[i] * chirp[i];
			kernel[i] = std::conj(chirp[i]);
			if (i > 0)
				kernel[n - i] = kernel[i];
		}
		transform(folded, -1.0);
		transform(kernel, -1.0);
		for (std::size_t i = 0; i < n; ++i)
			folded[i] *= kernel[i];
		transform(folded, 1.0);
		std::vector<double> power(length / 2 + 1);
		for (std::size_t k = 0; k < power.size(); ++k)
			power[k] = std::norm(folded[k]) / (static_cast<double>(n) * static_cast<double>(n));
		return power;
	}
}
