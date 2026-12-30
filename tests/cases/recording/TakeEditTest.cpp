// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/recording/TakeEditTest.h"
#include <cmath>
#include <cstdio>
#include <random>
#include "core/recording/MasterFeed.h"
#include "core/recording/TakeEdit.h"
#include "core/recording/TakeLibrary.h"
#include "core/recording/TakePeaks.h"
#include "core/recording/TakePlayer.h"
#include "core/recording/TakeStore.h"

namespace grmtest
{
	using namespace instrument;
	namespace
	{
		constexpr double RATE = 48000.0, TURN = juce::MathConstants<double>::twoPi;
		constexpr int FRAMES = 96000, BLOCK = 480;
		const int JOINT = juce::roundToInt(recording::GLIDE_SECONDS * RATE);

		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		// Its value tells which frame it is: two stretches are never taken for one another.
		float ramp(std::int64_t at) { return static_cast<float>(at % 9973) / 9973.0f - 0.5f; }
		float tone(std::int64_t at) { return static_cast<float>(0.5 * std::sin(TURN * 100.0 * static_cast<double>(at + 120) / RATE)); }

		juce::File take(const juce::File &folder, const char *name, float (*sound)(std::int64_t), int frames = FRAMES)
		{
			const auto file = folder.getChildFile(name);
			std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream>(file);
			const auto writer = juce::WavAudioFormat().createWriterFor(out, juce::AudioFormatWriterOptions{}.withSampleRate(RATE).withNumChannels(2).withBitsPerSample(32).withSampleFormat(juce::AudioFormatWriterOptions::SampleFormat::floatingPoint));
			juce::AudioBuffer<float> all(2, frames);
			for (int i = 0; i < frames; ++i)
			{
				all.setSample(0, i, sound(i));
				all.setSample(1, i, -sound(i));
			}
			writer->writeFromAudioSampleBuffer(all, 0, frames);
			return file;
		}

		bool gestures()
		{
			bool ok = true;
			TakeEdit edit(1000);
			ok &= expect(edit.isWhole() && !edit.canUndo() && edit.heard() == 1000, "a take that nobody touched is whole");
			edit.cut({200, 300});
			ok &= expect(edit.length() == 1000 && edit.heard() == 900 && edit.heardOf(250, false) == 200 && edit.shownOf(200, false) == 300 && edit.heardOf(250, true) == 250, "what is cut out stays in sight, and is not heard");
			ok &= expect(!edit.cut({220, 280}) && edit.undo() && edit.isWhole() && !edit.canUndo(), "cut again, nothing happens: one step back is the whole take");
			edit.redo();
			edit.bringBack(250);
			ok &= expect(edit.isWhole(), "it comes back");
			edit.silence({100, 150});
			ok &= expect(edit.heard() == 1000 && edit.clips().size() == 3 && edit.clips()[1].silent, "silenced, its length stays");
			edit.startOver();
			edit.copy({0, 100});
			edit.paste({500, 500});
			ok &= expect(edit.length() == 1100 && edit.heard() == 1100 && edit.shownOf(500, true) == 600 && edit.program(false).parts.size() == 3 && edit.program(true).parts.size() == 1, "pasted, it is longer; the original is what it was");
			edit.paste({500, 600});
			ok &= expect(edit.clips()[1].pasted && edit.clips()[2].cut && edit.heard() == 1100, "pasted over a stretch, that one is cut out");
			edit.startOver();
			edit.keepOnly({400, 600});
			ok &= expect(edit.heard() == 200 && edit.shownOf(0, false) == 400 && edit.shownOf(200, false) == 600, "only the selection is kept");
			edit.cut({400, 600});
			const TakeEdit none = edit;
			edit.copy({0, 1000});
			ok &= expect(none.heard() == 0 && none.program(false).parts.empty() && none.heardOf(700, false) == 0 && edit.copied() == 100, "all cut out: nothing is heard, and nothing takes the place of what was copied");
			edit.grab();
			edit.fade({300, 5000});
			edit.fade({400, 5000});
			ok &= expect(edit.release() && edit.undo() && edit.fades() == TakeFades{} && edit.heardFades().out == 0, "a fade that is pulled is one step");

			// Anything, in any order: the recording is always whole, and every step can be undone.
			std::mt19937 dice(7);
			const auto throws = [&](std::int64_t most) { return std::uniform_int_distribution<std::int64_t>(0, most)(dice); };
			int broken = 0;
			for (int game = 0; game < 200; ++game)
			{
				TakeEdit one(500);
				std::vector<TakeShape> seen{one.state()};
				for (int i = 0; i < 40; ++i)
				{
					auto a = throws(one.length()), b = throws(one.length());
					if (a > b)
						std::swap(a, b);
					bool did = false;
					switch (throws(7))
					{
					case 0: did = one.cut({a, b}); break;
					case 1: did = one.keepOnly({a, b}); break;
					case 2: did = one.silence({a, b}); break;
					case 3: one.copy({a, b}); break;
					case 4: did = one.length() < 20000 && one.paste({a, b}); break;
					case 5: did = one.paste({a, a}); break;
					case 6: did = one.bringBack(a); break;
					default: did = one.startOver(); break;
					}
					if (did)
						seen.push_back(one.state());
					broken += !TakeEdit::holds(one.state(), 500) || one.program(true).length() != 500 || one.program(false).length() != one.heard();
					const auto shown = one.shownOf(a, false);
					broken += a < one.heard() && one.heardOf(shown, false) != a;
				}
				for (auto i = seen.size(); i-- > 0; one.undo())
					broken += !(one.state() == seen[i]);
				broken += !one.isWhole();
				while (one.redo())
					;
				broken += !(one.state() == seen.back());
			}
			return ok & expect(broken == 0, "eight thousand gestures at random: the recording is always there, and every step back is right");
		}

		bool notes(const juce::File &folder)
		{
			bool ok = true;
			const auto file = take(folder, "Kept.wav", ramp, 1000);
			ok &= expect(TakeStore::read(file, 1000).shape.clips.empty(), "nothing is known of a take that nobody touched");
			TakeEdit edit(1000);
			edit.cut({200, 300});
			edit.copy({0, 50});
			edit.paste({900, 900});
			edit.silence({400, 500});
			edit.grab();
			edit.fade({10, 20});
			edit.release();
			TakeStore::write(file, 1000, {{96.5, 3.0, -1234, false}, edit.state()});
			const auto read = TakeStore::read(file, 1000);
			ok &= expect(read.shape == edit.state() && read.tempo.bpm == 96.5 && read.tempo.barQuarters == 3.0 && read.tempo.origin == -1234 && !read.tempo.steady, "what was made of it comes back as it was left, with its tempo");
			ok &= expect(TakeStore::read(file, 999).shape.clips.empty(), "but not over another sound under the same name");
			TakeStore::beside(file).replaceWithText("{\"frames\": 1000, \"clips\": [[0, 400, 0], [500, 1000, 1]]}");
			ok &= expect(TakeStore::read(file, 1000).shape.clips.empty(), "nor when its file was damaged");
			TakeStore::write(file, 1000, {{}, edit.state()});
			juce::File renamed;
			ok &= expect(TakeStore::rename(file, "Another name", renamed).isEmpty() && TakeStore::read(renamed, 1000).shape == edit.state() && !TakeStore::beside(file).exists(), "renamed, it follows");
			TakeStore::write(renamed, 1000, {});
			return ok & expect(!TakeStore::beside(renamed).exists() && renamed.existsAsFile(), "with nothing left to say, nothing is left on the disk");
		}

		std::vector<float> reads(const juce::File &file, const TakeProgram &program, int most, std::int64_t start = 0)
		{
			TakeReader reader(TakeLibrary::reader(file), std::make_shared<const TakeProgram>(program), start);
			std::vector<float> all;
			juce::AudioBuffer<float> block(2, 1000);
			while (static_cast<int>(all.size()) < most)
			{
				const int some = reader.read(block, juce::jmin(1000 - static_cast<int>(all.size()) % 7, most - static_cast<int>(all.size())));
				if (some == 0)
					break;
				for (int i = 0; i < some; ++i)
				{
					all.push_back(block.getSample(0, i));
					if (block.getSample(1, i) != -block.getSample(0, i))
						return {}; // the two sides go together
				}
			}
			return all;
		}

		float furthest(const std::vector<float> &sound)
		{
			float most = sound.empty() ? 1.0f : 0.0f;
			for (std::size_t i = 1; i < sound.size(); ++i)
				most = juce::jmax(most, std::abs(sound[i] - sound[i - 1]));
			return most;
		}
		// The tone itself, and a joint from one side of it to the other.
		const float SMOOTH = static_cast<float>(0.5 * TURN * 100.0 / RATE + 1.0 / JOINT + 0.0005);

		bool heard(const juce::File &folder)
		{
			bool ok = true;
			const auto steps = take(folder, "steps.wav", ramp), wave = take(folder, "wave.wav", tone);
			TakeEdit edit(FRAMES);
			auto all = reads(steps, edit.program(false), 2 * FRAMES);
			bool same = all.size() == FRAMES;
			for (std::size_t i = 0; i < all.size() && same; ++i)
				same = all[i] == ramp(static_cast<std::int64_t>(i));
			ok &= expect(same, "nobody touched it: it is read to the last bit");

			edit.cut({20000, 30123});
			edit.silence({40000, 45000});
			edit.copy({1000, 9000});
			edit.paste({60000, 60000});
			const auto program = edit.program(false);
			all = reads(steps, program, 2 * FRAMES);
			same = all.size() == static_cast<std::size_t>(edit.heard());
			std::int64_t start = 0;
			int looked = 0;
			for (const auto &part : program.parts)
			{
				const auto length = part.to - part.from;
				for (std::int64_t i = JOINT + 1; i < length && same; ++i, ++looked)
					same = all[static_cast<std::size_t>(start + i)] == (part.silent ? 0.0f : ramp(part.from + i));
				start += length;
			}
			ok &= expect(same && looked > 80000, "cut, silent and pasted: each stretch is the recording itself, but for its joint");
			all = reads(wave, program, 2 * FRAMES);
			ok &= expect(furthest(all) < SMOOTH, "no joint jumps");
			edit.keepOnly({10000, 15000});
			all = reads(wave, edit.program(false), FRAMES);
			ok &= expect(all.size() == 5000 && all.front() == 0.0f && std::abs(all.back()) < 0.01f && furthest(all) < SMOOTH, "what is kept from the middle of a wave begins and ends without a click");
			edit.startOver();
			edit.grab();
			edit.fade({24000, 48000});
			edit.release();
			all = reads(wave, edit.program(false), 2 * FRAMES);
			const auto loudest = [&](int from, int to)
			{
				float most = 0.0f;
				for (int i = from; i < to; ++i)
					most = juce::jmax(most, std::abs(all[static_cast<std::size_t>(i)]));
				return most;
			};
			ok &= expect(loudest(0, 480) < 0.01f && std::abs(loudest(11760, 12240) - 0.25f) < 0.02f && loudest(30000, 40000) > 0.499f && std::abs(loudest(71760, 72240) - 0.25f) < 0.02f && loudest(95500, 96000) < 0.01f, "it comes and goes as the curve that is drawn");

			auto round = TakeEdit(FRAMES).program(false);
			round.loopFrom = 5000;
			round.loopTo = 6111;
			all = reads(wave, round, 20000, 4000);
			ok &= expect(all.size() == 20000 && furthest(all) < SMOOTH, "a loop goes on as long as it is asked for, without a click");
			all = reads(steps, round, 20000, 4000);
			same = true;
			for (int turn = 0; turn < 10 && same; ++turn)
				for (int i = JOINT + 1; i < 1111 && same; ++i)
					same = all[static_cast<std::size_t>(1000 + turn * 1111 + i)] == ramp(5000 + i);
			ok &= expect(same, "and never drifts");
			all = reads(steps, round, 2 * FRAMES, 7000);
			return ok & expect(all.size() == FRAMES - 7000, "played from after the loop, it goes to its end");
		}

		struct Ear
		{
			explicit Ear(TakePlayer &its) : player(its) {}
			void hear(int blocks, float under = 0.0f)
			{
				for (int b = 0; b < blocks; ++b)
				{
					std::vector<float> l(BLOCK, under), r(BLOCK, under);
					player.render(l.data(), r.data(), BLOCK);
					sound.insert(sound.end(), l.begin(), l.end());
					juce::Thread::sleep(2);
				}
			}
			// The longest time without a sound, in frames.
			int hole() const
			{
				int longest = 0, now = 0;
				for (const float one : sound)
					longest = juce::jmax(longest, now = std::abs(one) < 0.02f ? now + 1 : 0);
				return longest;
			}
			TakePlayer &player;
			std::vector<float> sound;
		};

		bool changes(const juce::File &folder)
		{
			bool ok = true;
			const auto wave = take(folder, "long.wav", tone, 10 * FRAMES);
			TakePlayer player;
			player.prepare(RATE);
			Ear ear(player);
			TakeEdit edit(10 * FRAMES);
			const auto play = [&](std::int64_t from) { player.play(wave, std::make_shared<const TakeProgram>(edit.program(false)), from); };
			play(48000);
			ok &= expect(player.place() == 48000, "asked to play from somewhere, it is there at once");
			ear.hear(60);
			const auto place = player.place();
			ok &= expect(place > 48000 + 20 * BLOCK && place <= 48000 + 60 * BLOCK, "and it goes on from there");
			ear.sound.erase(ear.sound.begin(), ear.sound.begin() + 40 * BLOCK);
			for (int i = 0; i < 12; ++i)
			{
				edit.cut({200000 + i * 1000, 200500 + i * 1000});
				play(edit.heardOf(player.place(), false));
				ear.hear(i % 3 == 0 ? 1 : 12); // even while the last change is still coming
			}
			ear.hear(20);
			std::printf("    the longest hole: %d frames; the furthest between two samples: %.4f\n", ear.hole(), furthest(ear.sound));
			ok &= expect(ear.hole() < JOINT, "changed twelve times under the ear, there is never a hole");
			ok &= expect(furthest(ear.sound) < SMOOTH + 1.0f / JOINT, "nor a click"); // two decks and a joint, at the worst

			auto loop = edit.program(false);
			loop.loopFrom = 1000;
			loop.loopTo = 11000;
			player.play(wave, std::make_shared<const TakeProgram>(loop), 1000);
			ear.hear(80);
			ok &= expect(player.place() >= 1000 && player.place() < 11000, "in a loop, the playhead comes back with it");

			// Alone: what is played gives way, and comes back.
			ear.sound.clear();
			player.stop();
			ear.hear(20, 0.4f);
			player.hearAlone(true);
			const auto quiet = take(folder, "nothing.wav", [](std::int64_t) { return 0.0f; });
			player.play(quiet);
			ear.hear(60, 0.4f);
			const float during = std::abs(ear.sound.back());
			player.release();
			ear.hear(30, 0.4f);
			ear.sound.erase(ear.sound.begin(), ear.sound.begin() + 10 * BLOCK);
			ok &= expect(during < 1.0e-6f && std::abs(ear.sound.back() - 0.4f) < 1.0e-6f, "heard alone, it covers what is played, that comes back after it");
			float step = 0.0f;
			for (std::size_t i = 1; i < ear.sound.size(); ++i)
				step = juce::jmax(step, std::abs(ear.sound[i] - ear.sound[i - 1]));
			return ok & expect(step < 0.001f, "never at once");
		}

		bool bars()
		{
			bool ok = true;
			const std::vector<float> nothing(BLOCK);
			// So many blocks at that tempo, from that quarter of the bar.
			const auto recorded = [&](std::initializer_list<std::tuple<int, double, double>> passes)
			{
				MasterFeed feed;
				feed.open(RATE);
				juce::AudioBuffer<float> out(2, 4096);
				for (const auto &[blocks, bpm, from] : passes)
				{
					double inside = from;
					for (int b = 0; b < blocks; ++b)
					{
						feed.push(nothing.data(), nothing.data(), BLOCK, {bpm > 0.0, bpm, 4.0, std::fmod(inside, 4.0)});
						inside += BLOCK / RATE * bpm / 60.0;
						feed.pull(out);
					}
				}
				feed.close();
				return feed.tempo();
			};
			ok &= expect(!recorded({{100, 0.0, 0.0}}).known(), "nothing plays: a take has no bars");
			const auto one = recorded({{100, 0.0, 0.0}, {1000, 120.0, 0.0}, {50, 0.0, 0.0}});
			ok &= expect(one.steady && one.bpm == 120.0 && one.origin == 100 * BLOCK && one.barFrames(RATE) == 96000.0, "played after the take began, its bars start there");
			const auto inside = recorded({{1000, 120.0, 1.5}});
			ok &= expect(inside.steady && inside.origin == -36000, "begun inside a bar, they start before it");
			ok &= expect(!recorded({{100, 120.0, 0.0}, {100, 121.0, 0.4}}).steady && !recorded({{100, 120.0, 0.0}, {30, 0.0, 0.0}, {100, 120.0, 0.0}}).steady, "another tempo, or played again elsewhere: they cannot be drawn");
			return ok;
		}

		bool peaks(const juce::File &folder)
		{
			TakePeaks shape(TakeLibrary::reader(take(folder, "shape.wav", [](std::int64_t at) { return at == 70001 ? 0.9f : at > 90000 ? 0.4f : 0.1f; }, 300007)));
			for (int i = 0; i < 300 && !shape.isWhole(); ++i)
				juce::Thread::sleep(10);
			const auto near = [&](std::int64_t from, std::int64_t to, float wanted) { return std::abs(shape.highest(0, from, to) - wanted) < 1.0e-4f; };
			return expect(shape.isWhole() && near(0, 300007, 0.9f) && near(70001, 70002, 0.9f) && near(0, 60000, 0.1f) && near(72000, 88000, 0.1f) && near(300000, 300007, 0.4f) && near(300007, 400000, 0.0f) && near(-50, 10, 0.1f), "its shape is right from any distance");
		}
	}

	bool TakeEditTest::run()
	{
		const auto folder = juce::File::createTempFile("grm-edits");
		folder.createDirectory();
		bool ok = gestures();
		ok &= notes(folder);
		ok &= heard(folder);
		ok &= changes(folder);
		ok &= bars();
		ok &= peaks(folder);
		folder.deleteRecursively();
		return ok;
	}
}
