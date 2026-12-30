// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/LipWheelsTest.h"
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "core/midi/WheelConstants.hpp"
#include "core/projects/PresetState.h"
#include "core/scenes/SavedParameters.h"
#include "core/tuning/Tuning.h"
#include "core/winds/LipWheels.hpp"
#include "support/reference/TestConstants.hpp"
#include "support/stage/HeldNote.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr int KEY = 38;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		class Blower : public HeldNote
		{
		public:
			explicit Blower(int wheel, bool tightens = true, double velocity = 0.7)
			{
				load("Didgeridoo");
				set(lipwheels::WHEEL_ID, wheel);
				set(lipwheels::PITCH_WHEEL_ID, tightens);
				play(KEY, velocity);
			}
			Sound pull(double wheel) // the pitch wheel there
			{
				hand().wheel = wheel;
				hear(0.7);
				return hear(0.5);
			}
			// Of its fundamental, in cents from the key.
			static double cents(const Sound &x, int key = KEY)
			{
				double best = 0.0, most = 0.0;
				for (double c = -900.0; c <= 400.0; c += 5.0)
					if (const double a = partial(x, Tuning::noteFrequency(key) * std::exp2(c / 1200.0)); a > most)
					{
						most = a;
						best = c;
					}
				return best;
			}
		};

		bool tongue()
		{
			Blower who(lipwheels::Tongue);
			const auto rest = who.settle(0.0), half = who.settle(0.5), top = who.settle(1.0), back = who.settle(0.0);
			const auto highs = [](const auto &x) { return HeldNote::share(x, 1000.0, 4000.0); };
			std::printf("  tongue: %.1f dB of highs at rest, %.1f halfway, %.1f at the top, %.1f back; %.0f and %.0f cents\n", highs(rest), highs(half), highs(top), highs(back), Blower::cents(rest), Blower::cents(top));
			return check(highs(top) > highs(rest) + 4.0 && std::abs(highs(back) - highs(rest)) < 1.5, "the wheel takes the tongue forward, and the highs open")
				& check(std::abs(Blower::cents(top) - Blower::cents(rest)) < 60.0, "without letting the drone go");
		}

		bool breath()
		{
			Blower who(lipwheels::Breath, true, 1.0), soft(lipwheels::Breath, true, 0.4);
			const double quiet = HeldNote::level(soft.settle(0.0)), rest = HeldNote::level(who.settle(0.0)), top = HeldNote::level(who.settle(1.0)), down = HeldNote::level(who.settle(0.0));
			const double risen = HeldNote::level(soft.settle(1.0));
			std::printf("  breath: %.1f dB struck hard, %.1f wheel up, %.1f back down; a soft key %.1f, then %.1f\n", rest, top, down, quiet, risen);
			bool ok = check(risen > quiet + 3.0 && std::abs(risen - top) < 2.0, "the wheel blows a soft key up to the hardest breath");
			ok &= check(std::abs(down - quiet) < 2.0 && down < top - 3.0, "and brings a hard one back to a calm drone");
			who.settle(0.0);
			who.hand().blown = 0.0;
			who.hear(0.6);
			return ok & check(HeldNote::level(who.hear(0.3)) < quiet - 25.0, "a breath controller at nothing is silence");
		}

		bool tension()
		{
			Blower who(lipwheels::Tongue), bent(lipwheels::Tongue, false);
			const double rest = Blower::cents(who.pull(0.0)), up = Blower::cents(who.pull(1.0)), down = Blower::cents(who.pull(-1.0)), back = Blower::cents(who.pull(0.0));
			const double raised = Blower::cents(bent.pull(1.0)) - Blower::cents(bent.pull(0.0));
			std::printf("  lips: %.0f cents at rest, %.0f pulled up, %.0f let down, %.0f back; a plain bend moves %.0f\n", rest, up, down, back, raised);
			return check(up > rest + 10.0 && down < rest - 80.0 && std::abs(back - rest) < 15.0, "the pitch wheel tightens and slackens the lips")
				& check(up - rest < 0.8 * raised, "against a tube that holds them");
		}

		// Wherever the wheel is, on any key of a didgeridoo, the drone holds and does not shout.
		bool holds()
		{
			double least = 0.0, most = 0.0;
			for (int key : {29, 31, 33, 36, 38, 41, 45, 50})
			{
				Blower who(lipwheels::Tongue);
				who.play(key, 0.7);
				const double rest = HeldNote::level(who.pull(0.0));
				for (double wheel : {0.25, 0.5, 1.0, -0.3, -0.6, -0.8, -1.0, 0.0})
				{
					const double now = HeldNote::level(who.pull(wheel)) - rest;
					if (now < -3.0 || now > 6.0)
						std::printf("  key %d, wheel at %+.1f: %+.1f dB\n", key, wheel, now);
					least = std::min(least, now);
					most = std::max(most, now);
				}
			}
			std::printf("  over the keys, from %.1f to %+.1f dB of the drone\n", least, most);
			return check(least > -4.0 && most < 7.0, "the drone never lets go");
		}

		bool olderSounds()
		{
			bool ok = true;
			for (int exciter : {static_cast<int>(ExciterLips), static_cast<int>(ExciterBow)})
			{
				juce::XmlElement sound("PARAMETERS");
				SavedParameters(sound).add("m1_exciter", exciter);
				PresetState::upgrade(sound);
				const SavedParameters now(sound);
				const bool lips = exciter == ExciterLips;
				ok &= now.value(juce::String("m1_") + lipwheels::WHEEL_ID, -1.0) == (lips ? lipwheels::Vibrato : lipwheels::Tongue);
				ok &= now.value(juce::String("m1_") + lipwheels::PITCH_WHEEL_ID, -1.0) == (lips ? 0.0 : 1.0);
			}
			return check(ok, "lips saved before keep what the wheels did, new ones start as a player");
		}
	}

	bool LipWheelsTest::run()
	{
		bool ok = tongue();
		ok &= breath();
		ok &= tension();
		ok &= holds();
		return ok & olderSounds();
	}
}
