// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/recording/TakeFilesTest.h"
#include <cmath>
#include <cstdio>
#include "core/recording/TakeLibrary.h"
#include "core/recording/TakeNames.h"
#include "core/recording/TakePlayer.h"
#include "core/recording/TakeResampler.h"
#include "core/recording/TakeWriter.h"

namespace grmtest
{
	using namespace instrument;
	namespace
	{
		constexpr double RATE = 48000.0, TURN = juce::MathConstants<double>::twoPi;
		constexpr int BLOCK = 480;
		constexpr float NOTHING = 0.0f;

		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		float left(juce::int64 at, double rate = RATE) { return static_cast<float>(0.5 * std::sin(TURN * 100.0 * static_cast<double>(at) / rate)); }
		float right(juce::int64 at, double rate = RATE) { return static_cast<float>(0.3 * std::sin(TURN * 130.0 * static_cast<double>(at) / rate)); }

		// Plays `frames` into the feed, faster than they would be heard but never faster than the disk.
		void play(MasterFeed &feed, juce::int64 from, int frames, double rate = RATE)
		{
			std::vector<float> l(BLOCK), r(BLOCK);
			for (int at = 0; at < frames;)
			{
				const int some = juce::jmin(BLOCK - at % 7, frames - at); // no block of the same size
				for (int i = 0; i < some; ++i)
				{
					l[static_cast<std::size_t>(i)] = left(from + at + i, rate);
					r[static_cast<std::size_t>(i)] = right(from + at + i, rate);
				}
				feed.push(l.data(), r.data(), some);
				if ((at += some) % 48000 < BLOCK)
					juce::Thread::sleep(30);
			}
		}

		bool holds(const juce::File &file, juce::int64 frames, float tolerance)
		{
			const auto reader = TakeLibrary::reader(file);
			if (reader == nullptr || reader->lengthInSamples != frames || reader->numChannels != 2)
				return false;
			juce::AudioBuffer<float> read(2, static_cast<int>(frames));
			reader->read(&read, 0, static_cast<int>(frames), 0, true, true);
			float worst = 0.0f;
			for (int i = 0; i < frames; ++i)
				worst = juce::jmax(worst, std::abs(read.getSample(0, i) - left(i)), std::abs(read.getSample(1, i) - right(i)));
			return worst <= tolerance;
		}

		bool writes(const juce::File &folder)
		{
			bool ok = true;
			for (int f = 0; f < static_cast<int>(TakeFormat::Count); ++f)
			{
				const auto format = static_cast<TakeFormat>(f);
				const auto file = folder.getChildFile("format " + juce::String(f) + lookOf(format).extension), cut = folder.getChildFile("cut " + juce::String(f) + lookOf(format).extension);
				constexpr int FRAMES = 150001;
				MasterFeed feed;
				feed.push(&NOTHING, &NOTHING, 1); // nobody records: nothing happens
				feed.open(RATE);
				{
					TakeWriter writer(feed, file, format, RATE, {});
					ok &= expect(writer.isOpen(), lookOf(format).name);
					play(feed, 0, 100000);
					for (int i = 0; i < 200 && writer.seconds() < 100000 / RATE; ++i)
						juce::Thread::sleep(10);
					file.copyFileTo(cut); // the application falls here
					play(feed, 100000, FRAMES - 100000);
					feed.close();
					feed.push(&NOTHING, &NOTHING, 1);
				}
				ok &= expect(holds(file, FRAMES, format == TakeFormat::WavFloat ? 0.0f : 2.0e-7f), "every sample is there, and no other");
				const auto rest = TakeLibrary::reader(cut);
				ok &= expect(rest != nullptr && rest->lengthInSamples >= static_cast<juce::int64>(RATE) && feed.lost() == 0, "stopped by a crash, the file is there but for its last second");
			}
			return ok;
		}

		bool ends(const juce::File &folder)
		{
			bool ok = true;
			{
				MasterFeed feed;
				feed.open(RATE);
				TakeWriter nowhere(feed, folder.getChildFile("no such folder").getChildFile("take.wav"), TakeFormat::Wav24, RATE, {});
				ok &= expect(!nowhere.isOpen(), "a folder that is not there takes nothing");
				play(feed, 0, static_cast<int>(9.0 * RATE)); // and nobody empties the feed
				feed.close();
				ok &= expect(feed.lost() > 0 && feed.lost() < static_cast<std::int64_t>(1.2 * RATE), "what a late disk loses is counted");
			}
			const auto file = folder.getChildFile("full.wav");
			std::atomic<int> told{0};
			TakeWriter::keptFree.store(std::numeric_limits<std::int64_t>::max());
			{
				MasterFeed feed;
				feed.open(RATE);
				TakeWriter writer(feed, file, TakeFormat::Wav24, RATE, [&] { ++told; });
				play(feed, 0, static_cast<int>(3.0 * RATE));
				feed.close();
				for (int i = 0; i < 100 && writer.end() == TakeEnd::None; ++i)
					juce::Thread::sleep(10);
				ok &= expect(writer.end() == TakeEnd::DiskFull && told == 1, "a disk that fills up ends the take, and says so once");
			}
			TakeWriter::keptFree.store(recording::KEPT_FREE);
			const auto kept = TakeLibrary::reader(file);
			ok &= expect(kept != nullptr && kept->lengthInSamples >= static_cast<juce::int64>(RATE) && holds(file, kept->lengthInSamples, 2.0e-7f), "what was played before is whole");
			return ok;
		}

		bool names(const juce::File &folder)
		{
			bool ok = true;
			const auto legal = [](const char *text) { return TakeNames::legal(juce::String::fromUTF8(text)); };
			ok &= expect(legal("Raga: slow / fast?") == "Raga slow fast" && legal("  C# minor, one.. ") == "C# minor, one" && legal("CON") == "CON_" && legal("com1.old") == "com1.old_" && legal("...").isEmpty() && legal("\xe0\xa4\xb0\xe0\xa4\xbe\xe0\xa4\x97") == juce::String::fromUTF8("\xe0\xa4\xb0\xe0\xa4\xbe\xe0\xa4\x97"), "a name that every system takes, in every script");
			ok &= expect(legal(juce::String::repeatedString("long ", 100).toRawUTF8()).length() <= recording::LONGEST_NAME, "and never too long");
			const juce::Time now(2026, 11, 30, 14, 5, 12);
			const auto one = TakeNames::fresh(folder, "Sitar", now, ".wav");
			ok &= expect(one.getRelativePathFrom(folder).replaceCharacter('\\', '/') == "Sitar/Sitar 2026-12-30 14-05-12.wav", "it is called after its project and its time");
			one.getParentDirectory().createDirectory();
			one.replaceWithText("a");
			const auto two = TakeNames::fresh(folder, "Sitar", now, ".wav");
			ok &= expect(two != one && !two.exists(), "two takes in the same second are two files");
			two.replaceWithText("b");
			ok &= expect(TakeNames::fresh(folder, "???", now, ".wav").getParentDirectory().getFileName() == "Untitled", "a project without a name has a folder all the same");
			ok &= expect(TakeNames::told(one, "Sitar", now) == "Today, 14:05" && TakeNames::told(one, "Sitar", now + juce::RelativeTime::days(1)) == "Yesterday, 14:05" && TakeNames::told(one, "Drone", now).startsWith("Sitar, Today"), "the list tells when it was played, and of which project");
			juce::File renamed;
			ok &= expect(TakeNames::rename(one, two.getFileNameWithoutExtension(), renamed).isNotEmpty() && one.existsAsFile() && two.loadFileAsString() == "b", "a name that is taken is refused, and nothing is replaced");
			ok &= expect(TakeNames::rename(one, "The good one?", renamed).isEmpty() && renamed.getFileName() == "The good one.wav" && renamed.loadFileAsString() == "a" && TakeNames::told(renamed, "Sitar", now) == "The good one", "another one is given");
			const auto same = renamed;
			ok &= expect(TakeNames::rename(same, "THE GOOD ONE", renamed).isEmpty() && renamed.loadFileAsString() == "a", "or only its capitals");
			return ok;
		}

		// What the audio thread hears of the player, block after block at its own pace.
		struct Ear
		{
			explicit Ear(TakePlayer &its) : player(its) {}
			void hear(int blocks)
			{
				for (int b = 0; b < blocks; ++b)
				{
					std::vector<float> l(BLOCK), r(BLOCK);
					player.render(l.data(), r.data(), BLOCK);
					for (const float now : l)
					{
						if (std::abs(now - last) > jump)
						{
							jump = std::abs(now - last);
							where = static_cast<int>(heard.size());
						}
						last = now;
						heard.push_back(now);
					}
					if (b % 4 == 0)
						juce::Thread::sleep(8);
				}
			}
			double loudest() const
			{
				float most = 0.0f;
				for (const float one : heard)
					most = juce::jmax(most, std::abs(one));
				return most;
			}
			TakePlayer &player;
			std::vector<float> heard;
			float last = 0.0f, jump = 0.0f;
			int where = 0;
		};

		bool plays(const juce::File &folder)
		{
			bool ok = true;
			const auto tone = [&](const char *name, double rate, int frames)
			{
				const auto file = folder.getChildFile(name);
				MasterFeed feed;
				feed.open(rate);
				TakeWriter writer(feed, file, TakeFormat::Wav24, rate, {});
				play(feed, 120, frames, rate); // it begins at the top of its wave, as a take that is cut there
				feed.close();
				return file;
			};
			const auto one = tone("tone 48.wav", RATE, 48000), other = tone("tone 44.wav", 44100.0, 44100);
			for (const auto &file : {one, other})
			{
				TakePlayer player;
				player.prepare(RATE);
				Ear ear(player);
				ear.hear(3);
				ok &= expect(ear.loudest() == 0.0, "at rest, nothing is added");
				player.play(file);
				ear.hear(80);
				const double after = player.position();
				player.play(file); // again, from its start
				ear.hear(40);
				player.stop();
				ear.hear(30);
				ok &= expect(ear.loudest() > 0.49 && ear.loudest() < 0.51 && after > 0.5, "it is heard as it was played");
				std::printf("    the furthest between two samples: %.5f, the %dth\n", ear.jump, ear.where);
				ok &= expect(ear.jump < 0.5 * TURN * 100.0 / RATE + 0.5 / (recording::GLIDE_SECONDS * RATE) + 0.0005, "started, started again and stopped in the middle of a wave, it never jumps");
				ok &= expect(ear.last == 0.0f && player.playing() == juce::File(), "and it stops");
				player.play(file);
				ear.hear(130);
				juce::Thread::sleep(60);
				ear.hear(4);
				ok &= expect(player.playing() == juce::File() && ear.last == 0.0f && ear.jump < 0.01f, "left alone, it ends by itself, without a jump");
				// The period of the tone tells the rate it is played at.
				int rises = 0;
				ear.heard.clear();
				player.play(file);
				ear.hear(60);
				for (std::size_t i = 1; i < ear.heard.size(); ++i)
					rises += ear.heard[i - 1] < 0.0f && ear.heard[i] >= 0.0f;
				const double length = player.position();
				ok &= expect(std::abs(rises - 100.0 * length) <= 2.0, "at its own pitch, whatever the rate of the audio");
				player.release();
				ok &= expect(file.moveFileTo(file.getSiblingFile("moved " + file.getFileName())), "released, its file can be renamed at once");
			}
			return ok;
		}

		// The furthest it is from the same tone at the other rate, in dB of that tone; for a tone that rate cannot hold, what is left of it.
		double astray(double from, double to, double tone, bool held)
		{
			const int frames = static_cast<int>(from);
			juce::AudioBuffer<float> in(2, 1000), out(2, static_cast<int>(to) + 1000);
			TakeResampler resampler(from, to);
			int made = 0;
			for (int at = 0; at < frames;)
			{
				const int some = juce::jmin(1000 - at % 13, frames - at);
				for (int i = 0; i < some; ++i)
					for (int c = 0; c < 2; ++c)
						in.setSample(c, i, static_cast<float>(0.5 * std::sin(TURN * tone * (at + i) / from)));
				resampler.feed(in, some);
				made += resampler.make(out, made, out.getNumSamples() - made);
				at += some;
			}
			resampler.finish();
			made += resampler.make(out, made, out.getNumSamples() - made);
			if (made != static_cast<int>(to))
				return 0.0;
			double worst = 1.0e-9;
			for (int i = 500; i < made - 500; ++i) // but for its two ends, where the tone is cut
				worst = juce::jmax(worst, std::abs(out.getSample(1, i) - (held ? 0.5 * std::sin(TURN * tone * i / to) : 0.0)));
			return 20.0 * std::log10(worst / 0.5);
		}

		bool converts()
		{
			bool ok = true;
			for (const auto [from, to] : {std::pair{44100.0, 48000.0}, {48000.0, 44100.0}, {96000.0, 48000.0}, {48000.0, 192000.0}, {44100.0, 47999.0}})
			{
				const double lower = juce::jmin(from, to), low = astray(from, to, 997.0, true), high = astray(from, to, 0.45 * lower, true);
				std::printf("    %.0f to %.0f Hz: %.0f dB astray at 1 kHz, %.0f dB at %.0f Hz\n", from, to, low, high, 0.45 * lower);
				ok &= low < -90.0 && high < -80.0;
			}
			const double above = astray(96000.0, 48000.0, 27000.0, false);
			std::printf("    what 48 kHz cannot hold is left at %.0f dB\n", above);
			return expect(ok && above < -90.0, "from one rate to another, nothing is added, lost nor shifted");
		}

		bool sorts()
		{
			const auto one = [](const char *name, int minute, double seconds) { return TakeEntry{juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile(name), juce::Time(2026, 11, 30, 14, minute, 0), seconds}; };
			std::vector<TakeEntry> takes{one("take 10.wav", 3, 20.0), one("take 2.wav", 5, 60.0), one("Raga.flac", 4, 60.0)};
			const auto reads = [&](TakeOrder order)
			{
				TakeLibrary::sort(takes, order);
				juce::String all;
				for (const auto &take : takes)
					all << take.file.getFileNameWithoutExtension() << ", ";
				return all;
			};
			return expect(reads(TakeOrder::Newest) == "take 2, Raga, take 10, " && reads(TakeOrder::Oldest) == "take 10, Raga, take 2, " && reads(TakeOrder::Name) == "Raga, take 2, take 10, " && reads(TakeOrder::Longest) == "take 2, Raga, take 10, ",
						  "newest, oldest, by name, longest");
		}

		bool lists(const juce::File &folder)
		{
			TakeLibrary library;
			const auto waits = [&](auto condition)
			{
				for (int i = 0; i < 400 && !condition(); ++i)
					juce::Thread::sleep(10);
				return condition();
			};
			bool ok = true;
			library.look(folder.getChildFile("nothing yet"), {});
			ok &= expect(waits([&] { return library.bytesFree() > 0; }) && library.takes().empty() && !library.isThere(), "before the first take: no folder, and the room on its disk");
			library.look(folder, {});
			ok &= expect(waits([&] { return library.takes().size() >= 8; }), "the takes of every folder inside it");
			const auto takes = library.takes();
			ok &= expect(std::is_sorted(takes.begin(), takes.end(), [](const auto &a, const auto &b) { return a.written > b.written; }), "the latest first");
			ok &= expect(std::none_of(takes.begin(), takes.end(), [](const auto &one) { return one.file.getFileName() == "The good one.wav"; }), "what is no sound is left out");
			const int before = library.version();
			library.look(folder, takes.front().file);
			ok &= expect(waits([&] { return library.version() != before; }) && library.takes().size() + 1 == takes.size(), "the one that is being written is not in the list");
			return ok;
		}
	}

	bool TakeFilesTest::run()
	{
		const auto folder = juce::File::createTempFile("grm-takes");
		folder.createDirectory();
		bool ok = writes(folder);
		ok &= ends(folder);
		ok &= names(folder);
		ok &= converts();
		ok &= plays(folder);
		ok &= sorts();
		ok &= lists(folder);
		folder.deleteRecursively();
		return ok;
	}
}
