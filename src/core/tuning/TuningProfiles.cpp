// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/tuning/TuningProfiles.h"
#include <cmath>
#include "core/tuning/TemperamentConstants.hpp"

namespace instrument
{
	namespace
	{
		using Degrees = std::array<double, OCTAVE_SEMITONES>;

		// How far each degree sits from equal temperament, from where it is above the tonic, in octaves.
		template <class Octaves>
		Degrees away(Octaves octaves)
		{
			Degrees commas{};
			for (int d = 0; d < OCTAVE_SEMITONES; ++d)
				commas[static_cast<std::size_t>(d)] = temperament::COMMAS_PER_OCTAVE * (octaves(static_cast<std::size_t>(d)) - d / SEMITONES_PER_OCTAVE);
			return commas;
		}

		Degrees ratios(const Degrees &r) { return away([&](std::size_t d) { return std::log2(r[d]); }); }
		Degrees cents(const Degrees &c) { return away([&](std::size_t d) { return c[d] / 1200.0; }); }
		Degrees holdrian(const Degrees &c) { return away([&](std::size_t d) { return c[d] / temperament::COMMAS_PER_OCTAVE; }); }

		// A chain of equal fifths, `below` of them under the tonic.
		Degrees fifths(double octaves, int below)
		{
			constexpr int FIFTH = 7; // semitones
			Degrees places{};
			for (int k = -below; k < OCTAVE_SEMITONES - below; ++k)
			{
				const int degree = ((FIFTH * k) % OCTAVE_SEMITONES + OCTAVE_SEMITONES) % OCTAVE_SEMITONES;
				places[static_cast<std::size_t>(degree)] = k * octaves - std::floor(k * octaves);
			}
			return away([&](std::size_t d) { return places[d]; });
		}

		// Equal temperament with some degrees a quarter tone flat.
		Degrees quarterFlat(std::initializer_list<int> degrees)
		{
			Degrees commas{};
			for (int d : degrees)
				commas[static_cast<std::size_t>(d)] = -0.5 / temperament::COMMA_SEMITONES;
			return commas;
		}

		enum Note { C = 0, D = 2, G = 7, A = 9 };
	}

	const std::vector<TuningProfile> &TuningProfiles::all()
	{
		constexpr int ANY = TuningProfile::ANY_TONIC;
		constexpr const char *HARMONIC = "Fifths and thirds", *ARABIC = "Arabic maqamat", *TURKISH = "Turkish makams", *PERSIAN = "Persian dastgah", *JAVA = "Java";
		static const std::vector<TuningProfile> profiles{
			{"Equal temperament", "Equal", HARMONIC, ANY, {}},
			{"Just intonation", "Just", HARMONIC, ANY,
			 ratios({1.0, 16.0 / 15.0, 9.0 / 8.0, 6.0 / 5.0, 5.0 / 4.0, 4.0 / 3.0, 45.0 / 32.0, 3.0 / 2.0, 8.0 / 5.0, 5.0 / 3.0, 9.0 / 5.0, 15.0 / 8.0})},
			{"Pythagorean", "Pythag.", HARMONIC, ANY, fifths(std::log2(1.5), 5)},
			{"Quarter-comma meantone", "Meantone", HARMONIC, ANY, fifths(0.25 * std::log2(5.0), 3)},
			{"Maqam Rast", "Rast", ARABIC, C, quarterFlat({4, 11})},
			{"Maqam Bayati, Saba", "Bayati", ARABIC, D, quarterFlat({2})},
			{"Makam Rast, Nikriz", "Rast TR", TURKISH, G, holdrian({0, 5, 9, 14, 17, 22, 26, 31, 36, 40, 44, 48})},
			{"Makam U\xC5\x9F\xC5\x9F\x61k, Hicaz", "U\xC5\x9F\xC5\x9F\x61k", TURKISH, A, holdrian({0, 5, 8, 13, 17, 22, 27, 31, 35, 39, 44, 49})},
			{"Shur", "Shur", PERSIAN, G, cents({0, 90, 135, 295, 410, 500, 630, 700, 790, 905, 995, 1110})},
			{"Slendro", "Slendro", JAVA, C, cents({0, 100, 233.8, 300, 400, 478.9, 600, 712.9, 800, 900, 953.7, 1100})},
		};
		return profiles;
	}
}
