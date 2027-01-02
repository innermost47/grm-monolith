// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "VoiceLineTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/exciters/SungPitch.h"
#include "core/modules/ModuleControls.h"
#include "core/player/speech/Phrasing.h"
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/MouthDesk.hpp"

namespace grmtest
{
	using namespace instrument;

	namespace
	{
		constexpr double RATE = 48000.0;

		bool check(bool condition, const std::string &what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what.c_str());
			return condition;
		}

		double hz(double note) { return 440.0 * std::exp2((note - 69.0) / 12.0); }

		struct Drawn
		{
			explicit Drawn(double slide = PitchLine{}.slide, double vibrato = 0.0, double scoop = 0.0)
			{
				pitch.draw({true, slide, scoop, vibrato});
				pitch.start(0, hz(57), vibrato, RATE, 0.0);
			}
			void hear(double seconds)
			{
				for (int i = static_cast<int>(seconds * RATE); i > 0; --i)
					notes.push_back(69.0 + 12.0 * std::log2(pitch.next() / 440.0));
			}
			double fastest(double from) const // semitones a second
			{
				double most = 0.0;
				for (auto i = static_cast<std::size_t>(from * RATE); i + 480 < notes.size(); ++i)
					most = std::max(most, std::abs(notes[i + 480] - notes[i]) / 0.01);
				return most;
			}
			double arrives(double from, double note) const // s after that, to within a tenth of a semitone for good
			{
				auto i = notes.size();
				while (i > static_cast<std::size_t>(from * RATE) && std::abs(notes[i - 1] - note) < 0.1)
					--i;
				return static_cast<double>(i) / RATE - from;
			}
			SungPitch pitch;
			std::vector<double> notes;
		};

		// It sets out and lands softly, slower for a longer way, and never faster than a voice can.
		bool slides()
		{
			bool ok = true;
			double before = 0.0;
			for (const double way : {2.0, 7.0, 12.0, -5.0})
			{
				Drawn one, quick(0.0);
				for (auto *line : {&one, &quick})
				{
					line->hear(1.0);
					line->pitch.join(hz(57 + way), 0.0);
					line->hear(1.5);
				}
				const auto at = [&](double t) { return (one.notes[static_cast<std::size_t>((1.0 + t) * RATE)] - 57.0) / way; };
				const double time = one.arrives(1.0, 57 + way), limit = (way > 0.0 ? 10.8 + 5.6 * way : 8.9 - 6.2 * way);
				ok &= check(at(0.01) < 0.06 && at(0.4 * time) > 0.5 && quick.fastest(1.0) < 1.02 * limit && quick.fastest(1.0) > 0.9 * limit && one.fastest(1.0) < 0.7 * limit,
					std::to_string(way) + " semitones: it leaves softly, in " + std::to_string(time) + " s, and at its quickest as fast as a voice goes (" + std::to_string(quick.fastest(1.0)) + " of " + std::to_string(limit) + " semitones/s)");
				if (way > 0.0)
					ok &= check(time > before, "a longer way takes longer");
				before = time;
			}
			return ok;
		}

		bool keepsUp()
		{
			Drawn run;
			double worst = 0.0;
			for (int k = 0; k < 12; ++k)
			{
				run.pitch.join(hz(57 + 2 * (k % 3)), 0.0);
				run.hear(0.2);
				worst = std::max(worst, std::abs(run.notes.back() - (57.0 + 2 * (k % 3))));
			}
			double jump = 0.0;
			Drawn back(1.0);
			back.hear(1.0);
			back.pitch.join(hz(69), 0.0);
			back.hear(0.1);
			back.pitch.join(hz(57), 0.0); // it changes its mind on the way
			back.hear(1.0);
			for (std::size_t i = 1; i < back.notes.size(); ++i)
				jump = std::max(jump, std::abs(back.notes[i] - back.notes[i - 1]));
			Drawn bend(1.0);
			bend.hear(1.0);
			double behind = 0.0;
			for (int i = 0; i < 750; ++i) // a wheel, a semitone in a second
			{
				bend.pitch.aim(hz(57.0 + i / 750.0));
				bend.hear(1.0 / 750.0);
				behind = std::max(behind, std::abs(bend.notes.back() - (57.0 + i / 750.0)));
			}
			return check(worst < 0.3, "in a run of five notes a second, each is reached (" + std::to_string(worst) + " semitones away at most)") &
				check(jump < 0.06, "turned back on its way, it never jumps (" + std::to_string(jump) + ")") & check(behind < 0.08, "a bend is followed closely (" + std::to_string(behind) + ")");
		}

		bool blooms()
		{
			Drawn held(0.1, 30.0);
			held.hear(3.0);
			const auto swing = [&](double from, double to)
			{
				const auto [low, high] = std::minmax_element(held.notes.begin() + static_cast<std::ptrdiff_t>(from * RATE), held.notes.begin() + static_cast<std::ptrdiff_t>(to * RATE));
				return 50.0 * (*high - *low);
			};
			held.pitch.join(hz(59), 30.0);
			held.hear(0.35);
			const bool carried = Phrasing::swell(held.pitch.sung()) < 0.01 && std::abs(held.pitch.held() - 0.35) < 0.002;
			held.pitch.inhale();
			held.hear(0.35);
			Drawn under(0.1, 0.0, 60.0);
			under.hear(0.6);
			bool ok = check(swing(0.0, 0.5) < 1.0 && swing(0.7, 0.9) < 12.0 && std::abs(swing(2.2, 2.9) - 30.0) < 2.0, "the vibrato comes late, and opens little by little (" + std::to_string(swing(0.7, 0.9)) + ", then " + std::to_string(swing(2.2, 2.9)) + " cents)");
			ok &= check(carried && Phrasing::swell(held.pitch.sung()) > 0.25 && swing(3.5, 3.7) < 1.0, "a slide keeps the breath, an inhalation renews the swell and lets the vibrato rest");
			ok &= check(std::abs(under.notes.front() - 56.4) < 0.02 && std::abs(under.notes.back() - 57.0) < 0.02, "a scoop starts under the note and reaches it");
			return ok & check(Phrasing::swell(0.0) == 0.0 && Phrasing::swell(0.35) > 0.25 && Phrasing::swell(2.0) < 0.02, "the breath opens, then thins");
		}

		// Under the keys: in tune, and each knob is heard.
		bool sings()
		{
			const auto play = [](const char *knob, float value)
			{
				auto desk = std::make_unique<MouthDesk>(1, static_cast<float>(Voicing::MonoLegato));
				desk->set(vocal::MOUTH_KEYS_ID, 0.0f);
				if (knob != nullptr)
					desk->set(knob, value);
				desk->turn();
				desk->down(57);
				desk->hear(0.9);
				desk->down(64);
				desk->hear(0.3); // what is heard is an average over the last fifth of a second
				return desk;
			};
			auto plain = play(nullptr, 0.0f), slow = play(vocal::SLIDE_ID, 100.0f), fast = play(vocal::SLIDE_ID, 0.0f);
			const double there = plain->off(64), late = slow->off(64), soon = fast->off(64);
			plain->hear(0.7);
			bool ok = check(late < there - 40.0 && there < soon - 20.0, "under the keys, Slide says how slowly it goes (" + std::to_string(late) + ", " + std::to_string(there) + ", " + std::to_string(soon) + " cents, three tenths of a second after the key)");
			ok &= check(std::abs(plain->off(64)) < 40.0, "and it lands in tune (" + std::to_string(plain->off(64)) + " cents)");
			ControlContext words{}, solo{};
			words.geom = solo.geom = GEOM_VOCAL_TRACT;
			words.exciter = solo.exciter = ExciterVoice;
			words.voiceStyle = vocal::Words;
			solo.voiceStyle = vocal::Solo;
			for (const char *knob : {vocal::SLIDE_ID, vocal::SCOOP_ID, vocal::VIBRATO_ID})
				ok &= check(ModuleControls::view(knob, words).heard && !ModuleControls::view(knob, solo).heard && !ModuleControls::view(knob, solo).why.empty(), std::string(knob) + " says why it is off elsewhere");
			return ok;
		}
	}

	bool VoiceLineTest::run() { return slides() & keepsUp() & blooms() & sings(); }
}
