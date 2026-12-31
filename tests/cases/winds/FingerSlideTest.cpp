// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/FingerSlideTest.h"
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/projects/PresetState.h"
#include "core/scenes/SavedParameters.h"
#include "core/tuning/Tuning.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FingerSlide.h"
#include "core/winds/FluteConstants.hpp"
#include "support/reference/TestConstants.hpp"
#include "support/stage/Flutist.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Sound = HeldNote::Sound;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		double semitones(double from, double to) { return SEMITONES_PER_OCTAVE * std::log2(to / from); }

		// The way itself, without any sound.
		bool way()
		{
			bool ok = true;
			for (int interval : {1, 2, 7, 12, -1, -5, -12})
				for (double lasts : {0.01, 0.6})
				{
					const double from = 440.0, to = from * std::exp2(interval / SEMITONES_PER_OCTAVE);
					FingerSlide fingers;
					fingers.start(from, to, 0.4, 0.8, lasts);
					double before = from, furthest = 0.0;
					bool onward = true;
					int steps = 0;
					for (; fingers.isMoving() && steps < 100000; ++steps)
					{
						fingers.advance(0.0005);
						const double moved = semitones(before, fingers.frequency()) * (interval > 0 ? 1.0 : -1.0);
						onward &= moved >= -1e-9;
						furthest = std::max(furthest, moved);
						before = fingers.frequency();
					}
					ok &= onward && before == to && fingers.velocity() == 0.8 && std::abs(steps * 0.0005 - lasts) < 0.001 && (lasts < 0.1 || furthest < 0.12);
				}
			return check(ok, "up or down, the fingers only go forward, in their time, and end on the note");
		}

		struct Slur
		{
			double left = 0.0, lasts = 0.0, dip = 0.0, after = 0.0;
			int harmonic = 1;
		};

		// How the sound leaves one note for the other: until the new one is the strongest, and what is lost on the way.
		Slur slur(int flute, int interval, double slide, double struck = 0.7, double next = 0.7)
		{
			constexpr double WINDOW = 0.012, HOP = 0.002;
			Flutist who(flute);
			who.set(flutes::SLIDE.id, slide);
			who.play(struck);
			who.settle(0.0);
			const double before = HeldNote::level(who.hear(0.1));
			const int key = who.note() + interval;
			if (!who.tie(key, next))
				return {};
			const auto x = who.hear(1.6);
			const Sound held(x.end() - static_cast<long>(0.3 * DEFAULT_SAMPLE_RATE), x.end());
			const double to = Tuning::noteFrequency(key), from = who.hz();
			Slur s;
			s.after = HeldNote::level(held) - before;
			for (int n = 2; n <= 3; ++n)
				if (HeldNote::partial(held, n * to) > HeldNote::partial(held, s.harmonic * to))
					s.harmonic = n;
			double least = 0.0;
			const auto at = [&](double t)
			{
				const auto first = x.begin() + static_cast<long>(t * DEFAULT_SAMPLE_RATE);
				return Sound(first, first + static_cast<long>(WINDOW * DEFAULT_SAMPLE_RATE));
			};
			for (double t = 0.0; t < 1.2; t += HOP)
			{
				const auto now = at(t);
				if (HeldNote::partial(now, from) > HeldNote::partial(now, to))
					s.left = t;
				least = std::min(least, HeldNote::level(now) - std::min(before, before + s.after));
			}
			s.dip = least;
			return s;
		}

		bool heard()
		{
			bool ok = true;
			for (int id : {FluteBansuri, FluteConcert, FluteShakuhachi, FluteDizi, FluteRecorder, FluteNey})
				for (int interval : {2, 7, 12, -2, -5})
				{
					const auto quick = slur(id, interval, 10.0), slow = slur(id, interval, 400.0);
					std::printf("  %s, %+d: gone in %.0f ms, %.1f dB lost, %+.1f dB after, harmonic %d; rolled over 400 ms: %.0f ms, %.1f dB lost\n", flutes::SPECS[id].name, interval,
						1e3 * quick.left, quick.dip, quick.after, quick.harmonic, 1e3 * slow.left, slow.dip);
					ok &= quick.left < 0.05 && quick.harmonic == 1 && quick.dip > -14.0;
					// An octave has the fingers of its note: there is nothing to roll over, the breath leaps (WindLeapTest).
					ok &= (interval == 12 ? slow.left < 0.05 : slow.left > 0.12) && slow.left < 0.4 && slow.harmonic == 1 && slow.dip > -14.0;
				}
			return check(ok, "tied notes change at once or roll off the holes, in the register of the note");
		}

		// Nothing jumps under the fingers: the roughest sample of the way is no rougher than those of the two notes.
		bool smooth()
		{
			const auto roughest = [](const Sound &x, double from, double to)
			{
				double most = 0.0;
				for (auto i = static_cast<std::size_t>(from * DEFAULT_SAMPLE_RATE) + 3; i < static_cast<std::size_t>(to * DEFAULT_SAMPLE_RATE); ++i)
					most = std::max(most, std::abs(x[i] - 3.0 * x[i - 1] + 3.0 * x[i - 2] - x[i - 3]));
				return most;
			};
			double worst = 0.0;
			for (int id = FluteFree + 1; id < FluteCount; ++id)
				for (int interval : {1, 7, 12, -5})
					for (double slide : {10.0, 100.0})
					{
						Flutist who(id);
						if (flutes::SPECS[id].jet.pipes)
							continue;
						who.set(flutes::SLIDE.id, slide);
						who.play(0.9);
						who.settle(0.0);
						auto x = who.hear(0.3);
						who.tie(who.note() + interval, 0.9);
						const auto after = who.hear(0.8);
						x.insert(x.end(), after.begin(), after.end());
						const double rough = roughest(x, 0.29, 0.5) / std::max(roughest(x, 0.0, 0.29), roughest(x, 0.8, 1.1));
						if (rough > 1.3)
							std::printf("  %s, %+d in %.0f ms: %.2f\n", flutes::SPECS[id].name, interval, slide, rough);
						worst = std::max(worst, rough);
					}
			std::printf("  roughest sample of a slide: %.2f times those of its notes\n", worst);
			return check(worst < 1.6, "no click under the fingers");
		}

		bool strength()
		{
			const auto softer = slur(FluteBansuri, 2, 10.0, 0.9, 0.4), harder = slur(FluteBansuri, 2, 10.0, 0.4, 0.9), same = slur(FluteBansuri, 2, 10.0, 0.7, -1.0);
			std::printf("  tied softer %+.1f dB, harder %+.1f dB, as it was %+.1f dB\n", softer.after, harder.after, same.after);
			return check(softer.after < -4.0 && harder.after > 4.0 && std::abs(same.after) < 3.0, "a tied note is as strong as its own key");
		}

		bool panpipe()
		{
			Flutist who(FlutePan);
			who.play();
			who.hear(0.2);
			return check(!who.tie(who.note() + 2, 0.7), "a panpipe never slides");
		}

		bool olderSounds()
		{
			const auto opened = [](int flute, const juce::String &slide)
			{
				juce::XmlElement sound("PARAMETERS");
				SavedParameters saved(sound);
				saved.add("m1_geom", GEOM_OPEN_TUBE);
				saved.add("m1_exciter", ExciterBlow);
				saved.add(juce::String("m1_") + flutes::PARAMETER, flute);
				if (slide.isNotEmpty())
					saved.add(juce::String("m1_") + flutes::SLIDE.id, slide.getDoubleValue());
				PresetState::upgrade(sound);
				return SavedParameters(sound).value(juce::String("m1_") + flutes::SLIDE.id, -1.0);
			};
			const double shown = flutes::OLDER_SLIDE * flutes::SLIDE.shown;
			return check(opened(FluteBansuri, {}) == shown && opened(FluteBansuri, "250") == 250.0, "an older flute shows how long it slid, one that has its fingers keeps them");
		}
	}

	bool FingerSlideTest::run()
	{
		bool ok = way();
		ok &= heard();
		ok &= smooth();
		ok &= strength();
		ok &= panpipe();
		return ok & olderSounds();
	}
}
