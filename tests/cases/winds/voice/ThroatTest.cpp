// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/ThroatTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <vector>
#include "core/player/Mouth.h"
#include "core/player/MouthAnatomy.hpp"
#include "core/player/speech/People.hpp"
#include "core/player/voice/AirTube.h"
#include "core/player/voice/Throat.h"
#include "core/simd/FoldKernels.h"
#include "core/winds/VocalConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double RATE = 192000.0, SECONDS = 1.0, FROM = 0.5; // s
		constexpr double IN_TUNE = 15.0; // cents
		constexpr double BREATH = 3.0;	 // times the least that makes a voice

		bool expect(bool right, const char *what)
		{
			std::printf("    [%s] %s\n", right ? "ok" : "FAIL", what);
			return right;
		}

		std::vector<double> flowOf(int who, ThroatHold hold, double breath)
		{
			auto throat = std::make_unique<Throat>(5u);
			throat->start(who, RATE);
			auto air = std::make_unique<AirTube>(6u); // folds lean on the air of a mouth
			air->start(who, Mouth::pockets(who, people::BUILDS[who]), RATE);
			air->shape(Mouth::airway(people::BUILDS[who], anatomy::VOWEL_GESTURES[anatomy::VowelE]), 0.0, 1.0, 0.0);
			hold.gap = people::EASY_GAPS[who];
			hold.leak = people::CHINKS[who];
			throat->sing(hold);
			std::vector<double> flow;
			for (int n = 0; n < static_cast<int>(SECONDS * RATE); ++n)
			{
				const double push = breath * throat->threshold() * std::min(1.0, n / (0.05 * RATE));
				const double now = throat->pass(air->above(), air->impedance(), 1.0, push, 1.0, false);
				air->next(now);
				if (n >= FROM * RATE && n % 4 == 0)
					flow.push_back(now);
			}
			return flow;
		}

		// How alike the flow is one period of that later: 1 when it repeats exactly.
		double alike(const std::vector<double> &x, double hz)
		{
			const double lag = RATE / 4.0 / hz;
			const auto whole = static_cast<std::size_t>(lag);
			const double part = lag - static_cast<double>(whole);
			double mean = 0.0, both = 0.0, a = 0.0, b = 0.0;
			for (double v : x)
				mean += v / static_cast<double>(x.size());
			for (std::size_t i = 0; i + whole + 1 < x.size(); ++i)
			{
				const double p = x[i] - mean, q = (1.0 - part) * x[i + whole] + part * x[i + whole + 1] - mean;
				both += p * q;
				a += p * p;
				b += q * q;
			}
			return a > 0.0 && b > 0.0 ? both / std::sqrt(a * b) : 0.0;
		}

		double cents(const std::vector<double> &x, double hz)
		{
			double best = 0.9, at = 1e3;
			for (double off = -100.0; off <= 100.0; off += 1.0)
				if (const double how = alike(x, hz * std::exp2(off / 1200.0)); how > best)
				{
					best = how;
					at = off;
				}
			return at;
		}

		bool sameBits()
		{
			const auto *wide = FoldKernels::wide();
			if (wide == nullptr || &FoldKernels::get() != wide)
			{
				std::printf("    this processor has one width only\n");
				return true;
			}
			std::mt19937 dice(7u);
			std::uniform_real_distribution<double> any(-1.0, 1.0);
			FoldSlices fold[2];
			GlottisSlices between;
			for (int i = 0; i < FoldSlices::ROOM; ++i)
			{
				fold[0].lower[i] = 3e-4 * any(dice);
				fold[0].upper[i] = 3e-4 * any(dice);
				fold[0].body[i] = 1e-4 * any(dice);
				fold[0].lowerSpeed[i] = 0.3 * any(dice);
				fold[0].upperSpeed[i] = 0.3 * any(dice);
				between.lower[i] = 2e-4 * any(dice);
				between.upper[i] = 2e-4 * any(dice);
			}
			fold[1] = fold[0];
			const FoldLayer layer{1.0 / 1e-5, 8.0, 24.0, 20.0, 0.004, 0.02, 2e-6};
			const FoldStep step{layer, layer, {1.0 / 5e-5, 30.0, 0.0, 40.0, 0.01, 0.0, 0.0}, 3.0, 1e6, 800.0, 100.0, 1.0 / 384000.0};
			const FoldKernels *widths[] = {&FoldKernels::narrow(), wide};
			double areas[2] = {};
			for (int k = 0; k < 2; ++k)
				for (int n = 0; n < 200; ++n)
				{
					widths[k]->move(fold[k], between, step);
					areas[k] += widths[k]->area(fold[k].lower);
				}
			return expect(std::isfinite(areas[0]) && std::memcmp(fold, fold + 1, sizeof fold[0]) == 0 && std::memcmp(areas, areas + 1, sizeof areas[0]) == 0,
				"two or four slices at once, the same bits");
		}
	}

	bool ThroatTest::run()
	{
		bool ok = sameBits();
		constexpr double HZ[] = {130.8, 261.6, 392.0};
		for (int who = 0; who < SINGER_COUNT; ++who)
			for (const double turn : {0.8, 1.0, 1.3})
			{
				ThroatHold hold;
				hold.hz = HZ[who] * turn;
				const double off = cents(flowOf(who, hold, BREATH), hold.hz);
				const bool right = std::abs(off) < IN_TUNE;
				std::printf("    [%s] %s at %.0f Hz: %+.0f cents\n", right ? "ok" : "FAIL", vocal::SINGERS[who], hold.hz, off);
				ok &= right;
			}

		ThroatHold plain;
		plain.hz = 110.0;
		const auto clear = flowOf(SingerMan, plain, BREATH);
		for (const double note : {98.0, 131.0, 175.0})
			for (const double breath : {vocal::GROWL_BREATH_SOFT, vocal::GROWL_BREATH_LOUD})
			{
				auto slack = plain;
				slack.hz = note;
				slack.squeeze = vocal::WORDS_SQUEEZES[vocal::Kargyraa].rate;
				slack.squeezed = vocal::WORDS_SQUEEZES[vocal::Kargyraa].apart;
				const auto below = flowOf(SingerMan, slack, breath);
				const bool octave = alike(below, note / 2.0) > 0.97 && alike(below, note) < 0.95;
				std::printf("    [%s] kargyraa on %.0f Hz, breath %.1f: one period later %.2f, two %.2f\n", octave ? "ok" : "FAIL", note, breath, alike(below, note), alike(below, note / 2.0));
				ok &= octave;
			}
		auto harsh = plain;
		harsh.unlike = 0.15;
		harsh.squeeze = 0.4;
		harsh.squeezed = 1e-4;
		harsh.rim = 50.0;
		harsh.rimmed = -1e-4;
		const auto growl = flowOf(SingerMan, harsh, 1.9 * BREATH);
		std::printf("    growl: one period later %.3f, against %.3f\n", alike(growl, 110.0), alike(clear, 110.0));
		ok &= expect(alike(growl, 110.0) < 0.9 && alike(clear, 110.0) > 0.98, "a growl repeats itself no more, a clear voice does");
		double most = 0.0;
		for (double x : flowOf(SingerMan, plain, 0.0))
			most = std::max(most, std::abs(x));
		ok &= expect(most < 1e-9, "no breath, no flow");
		return ok;
	}
}
