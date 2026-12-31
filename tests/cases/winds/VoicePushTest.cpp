// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/VoicePushTest.h"
#include <cmath>
#include <cstdio>
#include "core/winds/VocalConstants.hpp"
#include "support/stage/HeldNote.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		// `lasts`: s, over which it is measured. The three voices of a section beat against each other: a moment of them says nothing.
		// `light`: slack folds that only follow a light breath (GROWL_BREATH_LOUD): pushed, they give no more.
		struct Voice { const char *preset; int key; double lasts; bool light; };
		constexpr Voice VOICES[] = {{"Man Singer", 50, 0.5, false}, {"Woman Singer", 64, 0.5, false}, {"Children Choir", 67, 8.0, false}, {"Kargyraa", 43, 0.5, true}};
		constexpr int NOTES = 6; // over which the attack of a section is measured, for the same reason

		double steady(HeldNote &who, const Voice &voice, double wheel)
		{
			who.settle(wheel);
			return HeldNote::level(who.hear(voice.lasts));
		}

		void ready(HeldNote &who, const Voice &voice, double wheelBlows, double belly = 0.0)
		{
			who.load(voice.preset);
			who.set(vocal::WHEEL_ID, wheelBlows);
			who.set(vocal::BELLY_ID, belly);
		}

		bool wheel(const Voice &voice)
		{
			HeldNote who;
			ready(who, voice, 1.0);
			who.play(voice.key, 0.8);
			const double usual = steady(who, voice, 0.0), half = steady(who, voice, 0.5), full = steady(who, voice, 1.0), down = steady(who, voice, 0.0);
			std::printf("  %s: wheel halfway %+.1f dB, at its top %+.1f dB, back at its bottom %+.1f dB\n", voice.preset, half - usual, full - usual, down - usual);
			return check(voice.light ? full > usual - 0.5 : half > usual && full > half + 0.3, voice.light ? "slack folds hold under the wheel" : "the wheel pushes the voice") & check(down < usual - 0.3, "and brought back down it calms it");
		}

		bool controller(const Voice &voice)
		{
			HeldNote who;
			ready(who, voice, 0.0);
			who.play(voice.key, 0.8);
			const double usual = steady(who, voice, 0.0);
			who.hand().blown = 0.5;
			const double asked = steady(who, voice, 0.0);
			who.hand().blown = 1.0;
			const double hard = steady(who, voice, 0.0);
			who.hand().blown = 0.0;
			const double none = steady(who, voice, 0.0);
			std::printf("  %s: a breath controller halfway %+.1f dB, at its top %+.1f dB, at its bottom %+.1f dB\n", voice.preset, asked - usual, hard - usual, none - usual);
			return check(std::abs(asked - usual) < 1.0, "halfway, it is the breath the note asks for") & check(hard > usual + 0.3, "at its top it pushes")
				& check(none < usual - 40.0, "without breath, no voice");
		}

		// The same note, with the belly and without: louder as it begins, the same once it is settled.
		bool belly(const Voice &voice)
		{
			double first = 0.0, later = 0.0;
			const int notes = voice.lasts > 1.0 ? NOTES : 1;
			for (int n = 0; n < notes; ++n)
			{
				HeldNote plain, pushed;
				ready(plain, voice, 0.0);
				ready(pushed, voice, 0.0, 100.0);
				const auto over = [&](double seconds) { return HeldNote::level(pushed.hear(seconds)) - HeldNote::level(plain.hear(seconds)); };
				plain.play(voice.key + n, 0.9);
				pushed.play(voice.key + n, 0.9);
				over(0.05);
				first += over(0.15) / notes;
				over(1.3);
				later += over(voice.lasts) / notes;
			}
			std::printf("  %s: with all the belly, %+.1f dB as the note begins, %+.1f dB a second and a half later\n", voice.preset, first, later);
			return check(first > 1.0, "the attack is pushed") & check(std::abs(later) < 1.0, "and the note goes on as it was");
		}
	}

	bool VoicePushTest::run()
	{
		bool ok = true;
		for (const auto &voice : VOICES)
			ok &= wheel(voice) & controller(voice) & belly(voice);
		return ok;
	}
}
