// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/voice/AirTubeTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <random>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/player/AirwayAcoustics.h"
#include "core/player/Mouth.h"
#include "core/player/MouthAnatomy.hpp"
#include "core/player/speech/People.hpp"
#include "core/player/voice/AirTube.h"
#include "core/player/voice/AirwayConstants.hpp"
#include "core/player/voice/Teeth.h"
#include "core/simd/AirKernels.h"
#include "core/winds/VocalConstants.hpp"
#include "models/winds/Singer.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double RATE = 192000.0;
		constexpr int ORDER = 192;							 // samples between two orders
		constexpr double LUNGS = 800.0, THROUGH = 4e6;		 // Pa, and what folds held apart let by, Pa.s/m^3 (speech; an order of magnitude)
		constexpr double SPEECH = 60.0;						 // dB, someone who speaks normally, a metre away (ISO 9921)
		constexpr const char *PEOPLE[] = {"man", "woman", "child"};

		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		AirwayPockets beside(int who) { return Mouth::pockets(who, people::BUILDS[who]); }

		// A mouth with teeth, pinched to that many cm^2 around one slice.
		AirwayShape pinched(int who, const MouthGesture &g, double place, double left, double reach = 1.6)
		{
			auto m = Mouth::airway(who, g);
			Teeth::put(m, people::TEETH[who], g.jaw);
			for (int i = 0; i < AIRWAY_SECTIONS; ++i)
			{
				const double x = (i + 0.5 - place) / reach, share = std::min(1.0, 1.15 * std::exp(-x * x));
				m.area[i] = std::min(m.area[i], m.area[i] + share * (left - m.area[i]));
			}
			return m;
		}

		double power(const std::vector<double> &x, std::size_t from, std::size_t count, double hz)
		{
			double re = 0.0, im = 0.0;
			for (std::size_t n = 0; n < count; ++n)
			{
				const double window = 0.5 - 0.5 * std::cos(2.0 * PI * (n + 0.5) / count), angle = 2.0 * PI * hz * n / RATE;
				re += window * x[from + n] * std::cos(angle);
				im += window * x[from + n] * std::sin(angle);
			}
			return (re * re + im * im) / (static_cast<double>(count) * count);
		}
		double level(const std::vector<double> &x, std::size_t from, std::size_t count)
		{
			double sum = 1e-30;
			for (std::size_t n = from; n < from + count; ++n)
				sum += x[n] * x[n];
			return 10.0 * std::log10(sum / count);
		}

		// Struck at the glottis by a drop of air, it rings where AirwayAcoustics says.
		// How long a mouth is over what it was born with, as the Tract Length knob makes it.
		void stretch(AirwayShape &shape, double longer)
		{
			shape.step *= longer;
			shape.velum *= longer;
		}

		// `length`: of the tract on the knob, m; 0: their own.
		bool rings(double length)
		{
			constexpr double HEARD = 10000.0; // Hz: above, a mouth of 2 cm rings where no vowel does, over the few samples a swing has
			constexpr double FAR = 0.07;
			bool ok = true;
			for (int who = 0; who < SINGER_COUNT; ++who)
				for (const int vowel : {anatomy::VowelA, anatomy::VowelI, anatomy::VowelU})
				{
					auto shape = Mouth::airway(who, anatomy::VOWEL_GESTURES[vowel]);
					if (length > 0.0)
						stretch(shape, length / vocal::TRACT_LENGTHS[who]);
					shape.pockets = length <= 0.0 ? beside(who) : AirwayPockets{};
					const auto known = AirwayAcoustics::solve(shape, 3);
					auto air = std::make_unique<AirTube>(1u);
					air->start(who, shape.pockets, RATE);
					air->shape(shape, 0.0, 1.0, 0.0);
					std::vector<double> heard(static_cast<std::size_t>(0.08 * RATE));
					for (std::size_t n = 0; n < heard.size(); ++n)
					{
						const double t = n / RATE * 5000.0;
						air->next(t < 1.0 ? 1e-7 * (1.0 - std::cos(2.0 * PI * t)) : 0.0);
						heard[n] = air->above();
					}
					for (int k = 0; k < 2 && known.hz[k] < HEARD; ++k)
					{
						double best = 0.0, at = 0.0;
						for (double hz = known.hz[k] * 0.9; hz < known.hz[k] * 1.1; hz *= 1.004)
							if (const double p = power(heard, 0, heard.size(), hz); p > best)
							{
								best = p;
								at = hz;
							}
						const double off = at / known.hz[k] - 1.0;
						if (std::abs(off) > FAR)
						{
							std::printf("    %s, vowel %d: %.0f Hz where %.0f was solved\n", PEOPLE[who], vowel, at, known.hz[k]);
							ok = false;
						}
					}
				}
			std::printf("    %.2f m from the folds to the lips (0: what they were born with):\n", length);
			return expect(ok, "it rings where its resonances were solved");
		}

		// The pockets beside the larynx swallow what has their own pitch: a hollow between 4 and 5.5 kHz, at the same place whatever the vowel, higher
		// in a woman (Dang & Honda 1997: 4054 to 4359 Hz in the mouth of one man, 5200 in that of another).
		bool hollow()
		{
			constexpr double LOW = 3900.0, HIGH = 5500.0, SAME = 0.05;
			bool ok = true;
			double where[SINGER_COUNT] = {};
			for (int who = 0; who < SINGER_COUNT; ++who)
			{
				double least = 1e9, most = 0.0;
				for (const int vowel : {anatomy::VowelA, anatomy::VowelE, anatomy::VowelI, anatomy::VowelO})
				{
					std::vector<double> loud[2];
					for (int with = 0; with < 2; ++with)
					{
						auto air = std::make_unique<AirTube>(1u);
						air->start(who, with ? beside(who) : AirwayPockets{}, RATE);
						air->shape(Mouth::airway(people::BUILDS[who], anatomy::VOWEL_GESTURES[vowel]), 0.0, 1.0, 0.0);
						std::vector<double> heard(static_cast<std::size_t>(0.04 * RATE));
						for (std::size_t n = 0; n < heard.size(); ++n)
							heard[n] = air->next(n == 1 ? 1e-7 : 0.0);
						for (double hz = 3000.0; hz < 8000.0; hz += 20.0)
						{
							double re = 0.0, im = 0.0;
							for (std::size_t n = 0; n < heard.size(); ++n)
							{
								re += heard[n] * std::cos(2.0 * PI * hz * n / RATE);
								im += heard[n] * std::sin(2.0 * PI * hz * n / RATE);
							}
							loud[with].push_back(re * re + im * im);
						}
					}
					std::size_t deepest = 0;
					for (std::size_t i = 0; i < loud[0].size(); ++i)
						if (loud[1][i] / loud[0][i] < loud[1][deepest] / loud[0][deepest])
							deepest = i;
					const double at = 3000.0 + 20.0 * deepest, lost = 10.0 * std::log10(loud[0][deepest] / loud[1][deepest]);
					std::printf("    %s, vowel %d: %.0f dB less at %.0f Hz\n", PEOPLE[who], vowel, lost, at);
					ok &= lost > 15.0;
					least = std::min(least, at);
					most = std::max(most, at);
				}
				ok &= least * (1.0 + SAME) > most && (who == SingerChild || (least > LOW && most < HIGH));
				where[who] = 0.5 * (least + most);
			}
			return expect(ok && where[SingerMan] < where[SingerWoman] && where[SingerWoman] < where[SingerChild], "the pockets beside the larynx leave their hollow, the same in every vowel");
		}

		// The breath of someone who says a sound: a vowel, then the mouth pinched there from 0.1 to 0.2 s, then the vowel again.
		struct Said { std::vector<double> heard; double behind = 0.0; };
		Said said(int who, const MouthGesture &g, double place, double left, double obstacle)
		{
			auto air = std::make_unique<AirTube>(5u);
			air->start(who, beside(who), RATE);
			Said s;
			for (int ms = 0; ms < 300; ++ms)
			{
				const double shut = std::clamp(std::min((ms - 80) / 20.0, (205 - ms) / 5.0), 0.0, 1.0);
				const auto open = pinched(who, g, 99.0, 0.0);
				auto m = pinched(who, g, place, left);
				for (int i = 0; i < AIRWAY_SECTIONS; ++i)
					m.area[i] = open.area[i] + shut * (m.area[i] - open.area[i]);
				air->shape(m, 0.0, 1.0 + shut * (obstacle * Teeth::struck(g.jaw) + (1.0 - Teeth::struck(g.jaw)) - 1.0), 0.0);
				for (int n = 0; n < ORDER; ++n)
					s.heard.push_back(air->next((LUNGS - air->above()) / (THROUGH + air->impedance())));
				if (ms == 195)
					s.behind = air->behind();
			}
			return s;
		}

		bool shuts()
		{
			bool ok = true;
			for (int who = 0; who < SINGER_COUNT; ++who)
				for (const double place : {43.5, 37.0, 25.0})
				{
					const auto s = said(who, anatomy::VOWEL_GESTURES[anatomy::VowelE], place, 0.0, 1.0);
					const auto at = [](double seconds) { return static_cast<std::size_t>(seconds * RATE); };
					double burst = 0.0, held = 0.0;
					for (std::size_t n = at(0.195); n < at(0.225); ++n)
						burst = std::max(burst, std::abs(s.heard[n]));
					for (std::size_t n = at(0.15); n < at(0.195); ++n)
						held = std::max(held, std::abs(s.heard[n]));
					const bool good = s.behind > 0.6 * LUNGS && s.behind < 1.05 * LUNGS && burst > 10.0 * held;
					std::printf("    %s, shut at %.0f: %.0f Pa behind, %.4f Pa outside, then %.3f\n", PEOPLE[who], place, s.behind, held, burst);
					ok &= good;
				}
			return expect(ok, "shut, the breath climbs behind and nothing gets out; open, it bursts");
		}

		bool hisses()
		{
			bool ok = true;
			for (int who = 0; who < SINGER_COUNT; ++who)
			{
				MouthGesture closed{0.10, 0.70, 0.50, 0.60, 0.52, 0.0}, ajar = closed;
				ajar.jaw = 0.45;
				const auto from = static_cast<std::size_t>(0.13 * RATE), count = static_cast<std::size_t>(0.06 * RATE);
				double high[2], low[2];
				const MouthGesture *jaws[] = {&closed, &ajar};
				for (int k = 0; k < 2; ++k)
				{
					const auto s = said(who, *jaws[k], 37.5, 0.10, 6.0);
					high[k] = low[k] = 1e-30;
					for (double hz = 4000.0; hz < 12000.0; hz += 31.0)
						high[k] += power(s.heard, from, count, hz);
					for (double hz = 300.0; hz < 3000.0; hz += 31.0)
						low[k] += power(s.heard, from, count, hz);
				}
				const double bright = 10.0 * std::log10(high[0] / low[0]), teeth = 10.0 * std::log10(high[0] / high[1]);
				std::printf("    %s: an s is %.0f dB brighter than it is dull, and loses %.0f dB when the teeth part\n", PEOPLE[who], bright, teeth);
				ok &= bright > 6.0 && teeth > 6.0;
			}
			return expect(ok, "squeezed behind the teeth, the air hisses; the jaw dropped, much less");
		}

		// Orders come a thousand times a second: they must not be heard as a note.
		bool movesQuietly()
		{
			auto air = std::make_unique<AirTube>(5u);
			air->start(SingerMan, beside(SingerMan), RATE);
			std::vector<double> heard;
			for (int ms = 0; ms < 400; ++ms)
			{
				const double way = 0.5 - 0.5 * std::cos(2.0 * PI * ms / 160.0);
				air->shape(Mouth::airway(SingerMan, anatomy::VOWEL_GESTURES[anatomy::VowelI].towards(anatomy::VOWEL_GESTURES[anatomy::VowelA], way)), 0.0, 1.0, 0.0);
				for (int n = 0; n < ORDER; ++n)
					heard.push_back(air->next(0.0));
			}
			const auto from = static_cast<std::size_t>(0.08 * RATE), count = static_cast<std::size_t>(0.32 * RATE);
			double worst = 0.0;
			for (int k = 1; k <= 5; ++k)
				worst = std::max(worst, power(heard, from, count, 1000.0 * k) * 8.0);
			const double whine = 10.0 * std::log10(worst + 1e-30) + 94.0; // dB over 20 uPa
			std::printf("    a mouth that moves without breath: %.0f dB at its loudest order, a metre away\n", whine);
			return expect(whine < SPEECH - 50.0, "a mouth that moves without breath is not heard");
		}

		bool sameBits()
		{
			const auto *wide = AirKernels::wide();
			if (wide == nullptr || &AirKernels::get() != wide)
			{
				std::printf("    this processor has one width only\n");
				return true;
			}
			std::mt19937 dice(11u);
			std::uniform_real_distribution<double> any(0.0, 1.0);
			MouthSlices mouth[2];
			StillSlices nose[2];
			for (int i = 0; i < MouthSlices::ROOM; ++i)
			{
				mouth[0].area[i] = 1e-4 * any(dice);
				mouth[0].narrow[i] = 1.0 / mouth[0].area[i];
				mouth[0].goal[i] = 1e-4 * any(dice);
				mouth[0].toward[i] = 1e-8 * any(dice);
				mouth[0].pressure[i] = 900.0 * any(dice);
				mouth[0].flow[i] = 1e-4 * (any(dice) - 0.5);
				mouth[0].drive[i] = any(dice);
			}
			for (int i = 0; i < StillSlices::ROOM; ++i)
			{
				nose[0].inertia[i] = 1e6 * (1.0 + any(dice));
				nose[0].still[i] = 1e4 * any(dice);
				nose[0].shed[i] = 1e4 * any(dice);
				nose[0].jet[i] = 1e8 * (any(dice) - 0.5);
				nose[0].spring[i] = 1e5 * any(dice);
				nose[0].flow[i] = 1e-4 * (any(dice) - 0.5);
			}
			for (double &skin : nose[0].skin)
				skin = 1e-4 * any(dice);
			mouth[1] = mouth[0];
			nose[1] = nose[0];
			const MouthStep step{4.2e2, 1.8e-6, 1.7e-4, 5e-4, 0.57, 0.06, 1.9e2, 0.0138, 0.0039, 0.02, 5.2e-6, 2e-3, 1.0};
			const AirKernels *widths[] = {&AirKernels::narrow(), wide};
			MouthSums sums[2]{};
			for (int k = 0; k < 2; ++k)
				for (int n = 0; n < 50; ++n)
				{
					widths[k]->crossMouth(mouth[k], step);
					sums[k] = widths[k]->yieldMouth(mouth[k], step);
					widths[k]->crossStill(nose[k], 0.06);
					widths[k]->fillStill(nose[k], 5.2e-6);
				}
			return expect(std::memcmp(mouth, mouth + 1, sizeof mouth[0]) == 0 && std::memcmp(nose, nose + 1, sizeof nose[0]) == 0 && std::memcmp(sums, sums + 1, sizeof sums[0]) == 0,
						  "two or four at once, the same bits");
		}

		// Whatever the mouth, wherever it shuts and at every rate a host may ask, it stays a sound.
		bool holds(double longer)
		{
			bool ok = true, longEnough = true;
			double loudest = 0.0;
			for (const double host : {44100.0, 48000.0, 88200.0, 96000.0, 192000.0})
				for (int who = 0; who < SINGER_COUNT; ++who)
				{
					const double rate = host * AirTube::steps(host);
					std::mt19937 dice(static_cast<unsigned>(host) + static_cast<unsigned>(who));
					std::uniform_real_distribution<double> any(0.0, 1.0);
					auto air = std::make_unique<AirTube>(3u);
					air->start(who, beside(who), rate);
					MouthGesture g{};
					double place = 40.0, left = 1.0, velum = 0.0, piston = 0.0, push = LUNGS;
					for (int ms = 0; ms < 1500; ++ms)
					{
						if (ms % 40 == 0)
						{
							g = {any(dice), any(dice), any(dice), any(dice), any(dice), 0.0, any(dice)};
							place = 11.0 + 33.0 * any(dice);
							left = any(dice) < 0.6 ? 0.2 * any(dice) - 0.05 : 9.0;
							velum = any(dice) < 0.4 ? anatomy::VELAR_OPENING * any(dice) : 0.0;
							piston = any(dice) < 0.3 ? 3e-4 * (any(dice) - 0.5) : 0.0;
							push = 3000.0 * any(dice);
						}
						auto m = pinched(who, g, place, std::max(0.0, left));
						longEnough &= m.step >= airway::SHORTEST;
						stretch(m, ms < 100 ? longer : std::pow(longer, 0.5 - 0.5 * std::cos(ms * 0.02))); // there from the start, then brought back to theirs, and again
						air->shape(m, velum, 10.0, piston);
						for (int n = 0; n < static_cast<int>(rate / 1000.0); ++n)
							loudest = std::max(loudest, std::abs(air->next((push - air->above()) / (THROUGH + air->impedance()))));
					}
					ok &= std::isfinite(loudest);
				}
			std::printf("    the loudest of all, %.2f times as long: %.1f Pa at a metre\n", longer, loudest);
			return expect(ok && loudest < 100.0, "any mouth, any place shut, any rate: it stays a sound") & expect(longEnough, "no slice is shorter than sound allows");
		}
	}

	bool AirTubeTest::run()
	{
		bool ok = rings(0.0);
		for (const double length : {0.06, 0.05, 0.03, PARAM_SIZE_MIN})
			ok &= rings(length);
		ok &= hollow();
		ok &= shuts();
		ok &= hisses();
		ok &= movesQuietly();
		ok &= sameBits();
		for (const double longer : {1.0, 0.6, 0.3, 0.12, 18.0})
			ok &= holds(longer);
		return ok;
	}
}
