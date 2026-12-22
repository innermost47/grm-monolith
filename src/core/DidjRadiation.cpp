// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/DidjRadiation.h"
#include <stdexcept>
#include "core/exciters/LipTract.h"
#include "grm.hpp"

namespace instrument
{
	void DidjRadiation::tune(double frequency, double rate, const LipGesture &lips)
	{
		if (!(frequency > 0.0 && frequency * didj::FIRST < rate * MODE_NYQUIST_RATIO))
		{
			reset();
			return;
		}
		g = std::tan(PI * frequency / rate);
		inv = 1.0 / (1.0 + g * (g + 1.0 / didj::TRACKER_QUALITY));
		step = -std::expm1(-1.0 / (rate * LIPS_MOTION_SECONDS));
		limit = std::min<double>(didj::LAST_RADIATED + 1, rate * MODE_NYQUIST_RATIO / frequency);

		const bool moved = !active || frequency != tunedFrequency || lips.vowel != tuned.vowel ||
						   lips.vowelAmount != tuned.vowelAmount || lips.mouth != tuned.mouth;
		if (moved)
		{
			tuned = lips;
			tunedFrequency = frequency;
			const double shape = 2.0 * std::clamp(lips.vowel * lips.vowelAmount, 0.0, 1.0);
			const int index = shape < 1.0 ? 0 : 1;
			const auto &a = profiles()[index];
			const auto &c = profiles()[index + 1];
			// Lip flow divides between the valve and the mouth behind it: an impedance peak of the
			// mouth takes harmonics away, a minimum lets them out (Fletcher 2006, Tarnopolsky 2006).
			// The measured profiles stand for the neutral size, so only the change is applied.
			const auto mouth = LipTract::cavities(lips.vowel, lips.mouth, true);
			const auto neutral = LipTract::cavities(lips.vowel, LIPS_MOUTH_DEFAULT, true);
			const double load = lips.vowelAmount / didj::SOURCE_RESISTANCE;
			for (int n = didj::FIRST; n < limit; ++n)
			{
				const int k = n - didj::FIRST;
				const double hz = n * frequency;
				targets[k] = (a[k] + (shape - index) * (c[k] - a[k])) *
							 std::abs(1.0 + load * neutral.impedance(hz)) / std::abs(1.0 + load * mouth.impedance(hz));
			}
		}
		if (!active)
			gains = targets;
		active = true;
	}

	double DidjRadiation::levelDb(std::size_t profile, int order)
	{
		const auto &levels = didj::LEVELS[profile];
		if (order <= didj::LAST)
			return levels[static_cast<std::size_t>(order - didj::FIRST)];
		return levels.back() + didj::UPPER_SLOPE_DB * std::log2(static_cast<double>(order) / didj::LAST);
	}

	const didj::Profiles &DidjRadiation::profiles()
	{
		static const auto solved = []
		{
			didj::Profiles data{};
			for (std::size_t i = 0; i < data.size(); ++i)
			{
				grm::Network net;
				for (int n = didj::FIRST; n <= didj::LAST_RADIATED; ++n)
				{
					const auto id = std::to_string(n);
					net.add_node(id, 1.0);
					// Relative radiation power n^2 |U_n/U_1|^2 (Fletcher 2006).
					net.add_log("power" + id, {{id, 2.0}},
						levelDb(i, n) / 10.0 - 2.0 * std::log10(n), GRM_EXACT_SIGMA_DEX);
				}
				const auto r = net.solve();
				if (!r.converged)
					throw std::domain_error("Unsolved didgeridoo radiation");
				for (int n = didj::FIRST; n <= didj::LAST_RADIATED; ++n)
					data[i][n - didj::FIRST] = n * r[std::to_string(n)];
			}
			return data;
		}();
		return solved;
	}

	// A group delay growing linearly with the order is a phase lag growing with its square.
	const DidjRadiation::Dispersion &DidjRadiation::dispersion()
	{
		static const auto table = []
		{
			Dispersion data{};
			for (int n = didj::FIRST; n <= didj::LAST_RADIATED; ++n)
			{
				const double lag = PI * didj::DISPERSION_PERIODS * n * n / didj::LAST;
				data.cosine[n - didj::FIRST] = std::cos(lag);
				data.sine[n - didj::FIRST] = std::sin(lag);
			}
			return data;
		}();
		return table;
	}
}
