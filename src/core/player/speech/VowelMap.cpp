// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/VowelMap.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		// The first two resonances of a man's mouth, in Hz: the ten of the keys as they were measured (Calliope 1989), the others about where they lie (estimates).
		struct Place { const char *sign; double open, front; };
		constexpr Place PLACES[] = {{"u", 315, 764}, {"o", 383, 793}, {"\xc9\x94", 531, 998}, {"a", 684, 1256}, {"\xc9\x9b", 530, 1718}, {"e", 365, 1961}, {"i", 308, 2064}, {"\xc5\x93", 517, 1391},
			{"\xc3\xb8", 381, 1417}, {"y", 300, 1750}, {"\xc9\xa8", 310, 1480}, {"\xc9\xaf", 320, 1130}, {"\xc9\xaa", 410, 1830}, {"\xca\x8a", 430, 920}, {"\xc9\xa4", 455, 1090}, {"\xc3\xa6", 650, 1600},
			{"\xc9\x91", 690, 1040}, {"\xca\x8c", 590, 1180}, {"\xc9\x99", 460, 1500}, {"\xc9\x90", 610, 1370}, {"\xc9\x9c", 480, 1620}, {"\xc9\x92", 600, 880}};
		constexpr int COUNT = static_cast<int>(std::size(PLACES));
		constexpr double FRONT = 2300.0, BACK = 700.0, SHUT = 285.0, OPEN = 740.0; // Hz, the edges: an ear hears ratios
		constexpr double AT_IT = 12.0; // squared steps of the map: nearer than that to a vowel, one is on it

		struct Vowels
		{
			int sound[COUNT];
			VowelSpot at[COUNT];
			Vowels()
			{
				const auto step = [](double share) { return static_cast<std::uint8_t>(std::lround(255.0 * std::clamp(share, 0.0, 1.0))); };
				for (int i = 0; i < COUNT; ++i)
				{
					sound[i] = SpokenSounds::find(PLACES[i].sign);
					at[i] = {step(std::log(FRONT / PLACES[i].front) / std::log(FRONT / BACK)), step(std::log(PLACES[i].open / SHUT) / std::log(OPEN / SHUT))};
				}
			}
		};
		const Vowels &all()
		{
			static const Vowels vowels;
			return vowels;
		}
		double apart(VowelSpot a, VowelSpot b)
		{
			const double x = a.across - b.across, y = a.down - b.down;
			return x * x + y * y;
		}
	}

	int VowelMap::count() { return COUNT; }
	int VowelMap::vowel(int index) { return all().sound[index]; }
	VowelSpot VowelMap::spot(int index) { return all().at[index]; }

	VowelSpot VowelMap::spotOf(int sound)
	{
		for (int i = 0; i < COUNT; ++i)
			if (all().sound[i] == sound)
				return all().at[i];
		return {};
	}

	int VowelMap::nearest(VowelSpot at)
	{
		int best = 0;
		for (int i = 1; i < COUNT; ++i)
			if (apart(at, all().at[i]) < apart(at, all().at[best]))
				best = i;
		return all().sound[best];
	}

	void VowelMap::stand(int person, VowelSpot at, double *organs)
	{
		double sum = 0.0;
		std::fill(organs, organs + SpokenSound::ORGANS + 1, 0.0);
		for (int i = 0; i < COUNT; ++i)
		{
			const double far = AT_IT + apart(at, all().at[i]), share = 1.0 / (far * far);
			for (int q = 0; q <= SpokenSound::ORGANS; ++q)
				organs[q] += share * SpokenSounds::at(all().sound[i]).stands[person][q];
			sum += share;
		}
		for (int q = 0; q <= SpokenSound::ORGANS; ++q)
			organs[q] /= sum;
	}
}
