// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/feel/FeelEnergyTest.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/feel/AttackField.h"
#include "grm.hpp"
#include "support/measure/AllocationTracker.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr int PLAYER = 0, FOLLOWER = 1;
		constexpr float WRITTEN = 0.6f;

		bool check(bool passed, const char *what)
		{
			if (!passed)
				std::printf("    FAILED: %s\n", what);
			return passed;
		}

		// One musician at the keys, everybody else listening, a transport that rolls.
		class Stage
		{
		public:
			explicit Stage(FeelManner how = {}, int blockSize = 256, double sampleRate = DEFAULT_SAMPLE_RATE) : manner(how), block(blockSize), rate(sampleRate)
			{
				transport.playing = true;
				field->behave(manner);
				field->begin(transport, rate);
			}
			void wait(double seconds)
			{
				due += seconds * rate;
				while (done < static_cast<std::int64_t>(std::llround(due)))
				{
					const int count = static_cast<int>(std::min<std::int64_t>(block, static_cast<std::int64_t>(std::llround(due)) - done));
					for (int i = 0; i < count; ++i)
						field->hear(i);
					field->advance(count);
					done += count;
				}
			}
			// Strokes of the same strength, that many per second.
			void play(double seconds, float force, double pace = 3.0, int track = PLAYER)
			{
				for (int i = 0; i < static_cast<int>(std::lround(seconds * pace)); ++i)
				{
					field->touch(60, force, 1u << track, true);
					wait(0.6 / pace);
					field->touch(60, 0.0f, 1u << track, true);
					wait(0.4 / pace);
				}
			}
			double lift(int track = FOLLOWER) const { return field->lift(track); }
			float stroke(float written = WRITTEN) const { return field->articulate(FOLLOWER, written); }
			AttackField &operator*() { return *field; }
			AttackField *operator->() { return field.get(); }

		private:
			std::unique_ptr<AttackField> field = std::make_unique<AttackField>();
			TransportState transport;
			FeelManner manner;
			int block;
			double rate, due = 0.0;
			std::int64_t done = 0;
		};

		// What the energy solves is a network: three links, and the point where their tensions cancel out.
		bool network()
		{
			bool ok = true;
			for (const auto &[was, phrase, listening, rest, letting] : {std::array{0.4, 1.2, 0.5, -0.3, 0.05}, std::array{-1.0, 0.2, 0.01, 0.0, 0.9}, std::array{0.7, 0.0, 0.0, 0.0, 0.2}})
			{
				grm::Network links;
				links.add_node("energy", 0.0, true);
				const auto tie = [&](const char *name, double to, double stiffness)
				{
					if (stiffness > 0.0)
						links.add_sum(name, {{"energy", 1.0}}, to, 1.0 / std::sqrt(stiffness));
				};
				tie("inertia", was, 1.0);
				tie("phrase", phrase, listening);
				tie("rest", rest, letting);
				ok &= std::abs(links.solve()["energy"] - FeelEnergy::solve(was, phrase, listening, rest, letting)) < 1e-6;
			}
			return check(ok, "the energy is where the tensions of its network cancel out");
		}

		bool climb()
		{
			Stage soft, firm, busy, sharp;
			soft.play(6.0, 0.2f);
			firm.play(0.35, 0.8f);
			const double early = firm.lift();
			firm.play(6.0, 0.8f);
			busy.play(6.0, 0.6f, 8.0);
			std::printf("    a written stroke of %.2f: soft %.2f, firm %.2f, dense %.2f\n", WRITTEN, soft.stroke(), firm.stroke(), busy.stroke());
			bool ok = check(soft.stroke() < WRITTEN - 0.1f && soft.stroke() > 0.15f, "a soft phrase lightens the strokes and never loses them");
			ok &= check(firm.stroke() > WRITTEN + 0.1f && firm.stroke() < 0.97f, "a firm one carries them, with room left above");
			ok &= check(busy.lift() > 0.1, "a dense phrase of even strokes carries them too");
			ok &= check(early < 0.75 * firm.lift(), "it takes its time to climb");
			sharp.play(6.0, 0.45f);
			const double before = sharp.lift();
			sharp.play(0.35, 0.8f);
			const double one = sharp.lift();
			sharp.play(1.0, 0.45f);
			const double later = sharp.lift();
			ok &= check(one < before + 0.25 && later < before + 0.35, "one stroke that stands out hardly moves them");
			sharp.play(4.0, 0.45f);
			sharp.play(2.0, 0.8f);
			const double soon = sharp.lift();
			sharp.play(6.0, 0.8f);
			std::printf("    from %.2f: one accent %.2f, a second later %.2f; a firm phrase %.2f after two seconds, %.2f after eight\n", before, one, later, soon, sharp.lift());
			ok &= check(soon - before > 0.5 * (sharp.lift() - before), "a phrase that turns firm has them within two seconds");
			double heard[3]{};
			for (int i = 0; i < 3; ++i)
			{
				Stage stage;
				stage->carry(PLAYER, 0.5 * i);
				stage.play(6.0, 0.8f);
				heard[i] = stage.lift();
			}
			std::printf("    the same phrase, its influence at 0, half and whole: %.2f, %.2f, %.2f\n", heard[0], heard[1], heard[2]);
			ok &= check(std::abs(heard[0]) < 0.01 && heard[1] > 0.1 && heard[1] < 0.8 * heard[2] && std::abs(heard[2] - firm.lift()) < 0.15, "the influence of a player says how far the others go");
			Stage growing;
			double leap = 0.0;
			for (int i = 0; i < 40; ++i)
			{
				const double was = growing.lift();
				growing->touch(60, 0.25f + 0.017f * static_cast<float>(i), 1u << PLAYER, false);
				leap = std::max(leap, growing.lift() - was);
				growing.wait(0.25);
			}
			ok &= check(leap == 0.0 && growing.lift() > 0.7, "a phrase that grows carries them without a jump");
			ok &= check(firm->lift(PLAYER) == 0.0, "whoever plays is not carried by itself");
			ok &= check(firm.stroke(0.3f) < firm.stroke(0.5f) && firm.stroke(0.5f) < firm.stroke(0.9f), "the nuances the artist wrote stay in order");
			return ok;
		}

		// How long half of the energy lasts once nobody plays, from its height: a short phrase is still on its way there when it stops.
		double halving(Stage &stage)
		{
			double height = std::abs(stage.lift()), passed = 0.0;
			while (std::abs(stage.lift()) > 0.5 * height && passed < 60.0)
			{
				stage.wait(0.1);
				passed += 0.1;
				if (std::abs(stage.lift()) > height)
				{
					height = std::abs(stage.lift());
					passed = 0.0;
				}
			}
			return passed;
		}

		bool wayBack()
		{
			bool ok = true;
			double before = 0.0;
			std::printf("    firm for so long, then half is lost in:");
			for (const double climb : {0.7, 3.0, 8.0, 20.0, 60.0})
			{
				Stage stage;
				stage.play(climb, 0.95f);
				const double half = halving(stage);
				std::printf("  %.1f s: %.1f s", climb, half);
				ok &= half > before + 0.5;
				before = half;
			}
			std::printf("\n");
			ok = check(ok, "the longer the climb, the longer the way back");

			// A burst in the middle of a long calm: a stroke or two are only a nuance, a second and a half of it is heard, and leaves soon, whether
			// the musician stops or goes on calmly.
			Stage calm, still, firm;
			for (auto *one : {&calm, &still})
				one->play(60.0, 0.2f);
			const double soft = calm.lift();
			calm.play(0.34, 1.0f);
			ok &= check(calm.lift() < soft + 0.25, "two strokes after a long calm are only a nuance");
			calm.play(1.16, 1.0f);
			still.play(1.5, 1.0f);
			const double burst = calm.lift();
			calm.play(3.0, 0.2f);
			still.wait(5.0);
			firm.play(60.0, 0.95f);
			const double long_ = firm.lift();
			firm.wait(5.0);
			std::printf("    calm %.2f, one burst %.2f, three seconds of calm later %.2f, or five of silence %.2f. After a long climb five of silence leave %.2f of %.2f\n", soft, burst, calm.lift(), still.lift(), firm.lift(), long_);
			ok &= check(burst > soft + 0.5, "a burst after a long calm is heard");
			ok &= check(calm.lift() < soft + 0.35 * (burst - soft), "and three seconds of calm forget it");
			ok &= check(still.lift() < 0.6 * burst && firm.lift() > 0.85 * long_, "silence forgets it too, but not a long climb");

			// Soft for long, the others stay soft for a while: they do not swell when the musician stops.
			Stage hush;
			hush.play(60.0, 0.1f);
			const double quiet = hush.lift();
			hush.wait(5.0);
			return ok & check(quiet < -0.4 && hush.lift() < 0.8 * quiet, "a long soft phrase leaves them soft for a while");
		}

		bool glow()
		{
			Stage stage;
			stage.play(60.0, 0.85f);
			const double top = stage.lift();
			stage.wait(2.0);
			const double breath = stage.lift();
			stage.wait(4.0);
			const double held = stage.lift();
			stage.wait(10.0);
			const double half = stage.lift();
			stage.wait(30.0);
			const double end = stage.lift();
			// The musician goes on, softly: the others do not drop with the first notes.
			Stage calmer, colder;
			calmer.play(40.0, 0.9f);
			colder.play(1.5, 0.9f);
			const double high = calmer.lift(), low = colder.lift();
			calmer.play(1.0, 0.25f);
			colder.play(1.0, 0.25f);
			const double kept = calmer.lift() / high, lost = colder.lift() / low;
			calmer.play(14.0, 0.25f);
			std::printf("    softer for a second: %.0f %% is kept after a long climb, %.0f %% after a short one\n", 100.0 * kept, 100.0 * lost);
			Stage brief;
			brief.play(1.0, 0.9f);
			const double little = brief.lift();
			brief.wait(16.0);
			std::printf("    after a minute of firm playing: %.2f, 2 s later %.2f, 6 s %.2f, 16 s %.2f, 46 s %.2f. After three notes: %.2f, then %.2f\n", top, breath, held, half, end, little, brief.lift());
			bool ok = check(breath > 0.97 * top, "a breath between two phrases lets nothing fall");
			ok &= check(held > 0.85 * top, "after a long climb there is a plateau");
			ok &= check(half > 0.3 * top && half < 0.75 * top, "then half is lost in about the afterglow");
			ok &= check(end < 0.05 && stage.stroke() > WRITTEN - 0.02f, "at last every stroke is as it was written");
			ok &= check(kept > 0.6 && kept > lost + 0.1 && calmer.lift() < -0.4, "what was built up holds back the way down, then the soft phrase wins");
			ok &= check(brief.lift() < 0.25 * little, "after three notes it comes back sooner");
			return ok & wayBack();
		}

		// Never a jump, also when the musician comes back halfway down.
		bool smooth()
		{
			Stage stage;
			stage.play(20.0, 0.8f);
			stage.wait(12.0);
			double furthest = 0.0, last = stage.lift();
			const auto follow = [&](double seconds)
			{
				for (int i = 0; i < static_cast<int>(seconds * 100.0); ++i)
				{
					stage.wait(0.01);
					furthest = std::max(furthest, std::abs(stage.lift() - last));
					last = stage.lift();
				}
			};
			for (int i = 0; i < 12; ++i)
			{
				stage->touch(60, 0.62f, 1u << PLAYER, false);
				follow(0.33);
			}
			follow(10.0);
			return check(furthest < 0.03, "the musician comes back halfway down: it goes on from there");
		}

		bool sources()
		{
			// Louder than its own habit, whatever the habit is.
			Stage gentle;
			gentle.play(60.0, 0.25f);
			const double usual = gentle.lift();
			gentle.play(6.0, 0.5f);
			bool ok = check(gentle.lift() > usual + 0.4 && usual > -1.2, "a gentle player who leans in is heard leaning in");

			// A fixed velocity: only the density is left to speak.
			Stage plain;
			plain.play(20.0, 0.8f, 2.0);
			const double calm = plain.lift();
			plain.play(8.0, 0.8f, 9.0);
			ok &= check(plain.lift() > calm + 0.2, "keys that all weigh the same still speak by their number");

			// A chord is one stroke, whatever its number of fingers.
			Stage one, four;
			for (int i = 0; i < 12; ++i)
			{
				one->touch(60, 0.7f, 1u << PLAYER, false);
				for (int k : {48, 60, 64, 67})
				{
					four->touch(k, 0.7f, 1u << PLAYER, false);
					four.wait(0.004);
				}
				one.wait(0.5);
				four.wait(0.484);
			}
			ok &= check(std::abs(one.lift() - four.lift()) < 0.03, "a strummed chord counts once");

			// A drone is loud and says nothing. A voice that swells speaks without a single attack.
			const auto sing = [](bool swells)
			{
				Stage stage;
				for (int i = 0; i < 800; ++i)
				{
					const double level = swells ? 0.1 + 0.6 * (0.5 - 0.5 * std::cos(2.0 * PI * i / 400.0)) : 0.5;
					for (int n = 0; n < 441; ++n)
						stage->collect(0, {level * std::sin(0.05 * (441.0 * i + n)), 0.0});
					stage.wait(0.01);
				}
				return std::pair(stage.lift(), stage->source(SEQ_TRACKS).presence());
			};
			const auto drone = sing(false), voice = sing(true);
			std::printf("    drone: present %.2f, voice: present %.2f, lift %.2f\n", drone.second, voice.second, voice.first);
			ok &= check(drone.second < 0.1 && voice.second > 0.5, "a held drone leads nobody, a voice that swells does");
			return ok;
		}

		bool scores()
		{
			const auto line = [](Stage &stage, double seconds, float force)
			{
				for (int i = 0; i < static_cast<int>(seconds * 4.0); ++i)
				{
					stage->accent(2, i % 4 == 0 ? force + 0.15f : force);
					stage.wait(0.25);
				}
			};
			Stage alone;
			line(alone, 20.0, 0.5f);
			const double even = std::abs(alone.lift());
			line(alone, 8.0, 0.8f);
			const double crescendo = alone.lift();
			std::printf("    a written part that goes on: %.3f, that grows: %.2f\n", even, crescendo);
			bool ok = check(even < feel::STILL && alone.stroke(0.6f) > 0.6f, "an even part leaves the others as written, a crescendo takes them along");
			ok &= check(alone->lift(2) == 0.0, "and not itself");
			alone.play(6.0, 0.15f);
			ok &= check(alone.lift() < 0.0, "a hand that plays comes before what is written");
			return ok;
		}

		bool rests()
		{
			Stage stage;
			stage->settleAt(FOLLOWER, -0.6);
			stage.wait(40.0);
			bool ok = check(std::abs(stage.lift() + 0.6) < 0.05 && std::abs(stage.lift(2)) < 1e-9, "beside a drone, a part comes to the level of the drone");
			stage.play(8.0, 0.85f);
			ok &= check(stage.lift() > 0.4, "and leaves it with the musician");
			Stage none;
			none->stretch(FOLLOWER, FeelRange::of(0.5, 0.5, 0.5));
			none.play(8.0, 1.0f);
			ok &= check(none.stroke() == WRITTEN, "with no way to go, the part as it is written");
			return ok;
		}

		// The three knobs of a module: where the energy stands, and the two ends it never leaves.
		bool range()
		{
			const auto reached = [](FeelRange knobs, float force)
			{
				Stage stage;
				stage->stretch(FOLLOWER, knobs);
				stage.play(12.0, 0.5f);
				stage.play(12.0, force, 8.0);
				return std::pair(FeelRange::effort(stage.lift()), stage.stroke(0.5f));
			};
			bool ok = true;
			for (const auto &[least, usual, most] : {std::array{0.15, 0.5, 0.85}, std::array{0.3, 0.6, 0.7}, std::array{0.6, 0.8, 0.98}, std::array{0.02, 0.1, 0.3}})
			{
				const auto knobs = FeelRange::of(least, usual, most);
				const auto soft = reached(knobs, 0.05f), firm = reached(knobs, 1.0f);
				Stage nobody;
				nobody->stretch(FOLLOWER, knobs);
				nobody.wait(2.0);
				std::printf("    %.2f %.2f %.2f: soft %.2f, nobody %.2f, firm %.2f\n", least, usual, most, soft.first, FeelRange::effort(nobody.lift()), firm.first);
				ok &= check(soft.first >= least - 1e-6 && soft.first < usual && firm.first <= most + 1e-6 && firm.first > usual, "each phrase stays between the least and the most");
				ok &= check(firm.first > usual + 0.5 * (most - usual) && std::abs(FeelRange::effort(nobody.lift()) - usual) < 1e-6, "a firm one nears the most, and nobody at all leaves it in the middle");
				ok &= check(std::abs(soft.second - soft.first) < 1e-3 && std::abs(firm.second - firm.first) < 1e-3, "a stroke written halfway is told by the knobs as it is");
			}
			const auto crossed = FeelRange::of(0.9, 0.4, 0.2);
			ok &= check(crossed.low == crossed.middle && crossed.high == crossed.middle, "ends that a host pulls across the middle stop there");
			Stage asleep;
			asleep->stretch(FOLLOWER, FeelRange::of(0.02, 0.5, 0.85));
			asleep->settleAt(FOLLOWER, -9.0);
			asleep.wait(60.0);
			return ok & check(FeelRange::effort(asleep.lift()) > 0.1, "a very soft drone does not make it mute");
		}

		bool steady()
		{
			const auto render = [](int block, double rate)
			{
				Stage stage({}, block, rate);
				stage.play(5.0, 0.3f);
				stage.play(4.0, 0.9f, 5.0);
				stage.wait(7.0);
				return stage.lift();
			};
			const double usual = render(256, DEFAULT_SAMPLE_RATE);
			bool ok = check(render(1, DEFAULT_SAMPLE_RATE) == usual && render(1777, DEFAULT_SAMPLE_RATE) == usual, "the same whatever the size of the blocks");
			ok &= check(std::abs(render(512, 96000.0) - usual) < 0.02, "and at another sample rate");
			Stage stage;
			AllocationTracker::begin();
			stage.play(2.0, 0.8f);
			stage->articulate(FOLLOWER, 0.5f);
			ok &= check(AllocationTracker::end() == 0, "without any allocation");
			return ok;
		}
	}

	bool FeelEnergyTest::run()
	{
		bool ok = network();
		ok &= climb();
		ok &= glow();
		ok &= smooth();
		ok &= sources();
		ok &= scores();
		ok &= rests();
		ok &= range();
		ok &= steady();
		return ok;
	}
}
