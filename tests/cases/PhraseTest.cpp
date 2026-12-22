// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PhraseTest.h"
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <memory>
#include <thread>
#include "core/GestureTargets.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/PatternBank.h"
#include "core/PhrasePlayer.h"
#include "support/AllocationTracker.h"
#include "support/BandEnergy.h"
#include "support/PresetSound.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double BPM = 120.0;
		constexpr double QUARTER_SAMPLES = DEFAULT_SAMPLE_RATE * SECONDS_PER_MINUTE / BPM;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		// The engine, one sequencer and its phrase player, run block by block like the plugin.
		class Stage
		{
		public:
			explicit Stage(const char *preset)
			{
				auto settings = ParameterRegistry::defaults();
				for (const auto &[id, value] : PresetSound::load(preset))
					settings.values[id] = value;
				auto model = std::make_unique<Model>();
				NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				engine->updateModel(*model);
				engine->setGestures(&player);
				player.follow(0, 0.0);
			}

			// Left channel from musical position `from`, for `quarters`.
			std::vector<float> play(double from, double quarters, int block, bool countAllocations = false)
			{
				const int total = static_cast<int>(std::lround(quarters * QUARTER_SAMPLES));
				std::vector<float> left(static_cast<size_t>(total)), right(static_cast<size_t>(total));
				TransportState transport;
				transport.playing = true;
				transport.bpm = BPM;
				if (countAllocations)
					AllocationTracker::begin();
				for (int at = 0; at < total; at += block)
				{
					transport.ppq = from + at / QUARTER_SAMPLES;
					OutputBuses buses;
					buses.mainLeft = left.data() + at;
					buses.mainRight = right.data() + at;
					engine->beginBlock(transport);
					player.render(*engine, buses, transport, DEFAULT_SAMPLE_RATE, 0, std::min(block, total - at));
					engine->endBlock();
				}
				if (countAllocations)
					allocations = AllocationTracker::end();
				return left;
			}

			std::unique_ptr<SequencerData> data = std::make_unique<SequencerData>();
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			PhrasePlayer player{*data};
			std::size_t allocations = 0;
		};

		double rmsDb(const std::vector<float> &x, double fromQuarter, double toQuarter)
		{
			double energy = 0.0;
			const auto first = static_cast<size_t>(fromQuarter * QUARTER_SAMPLES), last = static_cast<size_t>(toQuarter * QUARTER_SAMPLES);
			for (size_t i = first; i < last; ++i)
				energy += static_cast<double>(x[i]) * x[i];
			return 10.0 * std::log10(energy / static_cast<double>(last - first) + 1e-30);
		}

		Phrase drone(double length)
		{
			Phrase phrase;
			phrase.enabled = true;
			phrase.length = phrase.loopEnd = length;
			phrase.notes.push_back({0.0, length, 36, 0.8f});
			return phrase;
		}

		bool geometry()
		{
			Phrase p;
			p.length = 32.0;
			p.loopStart = 8.0;
			p.loopEnd = 16.0;
			p.notes = {{4.0, 2.0, 50, 0.8f}, {0.0, 6.0, 48, 0.8f}, {40.0, 1.0, 60, 0.8f}, {20.0, 1.0, 55, 0.8f}};
			p.curve(LfoVowel) = {{8.0, 1.0f}, {0.0, 0.0f}, {std::nan(""), 0.5f}};
			p.arrange();
			bool ok = check(p.notes.size() == 3 && p.notes[0].note == 48 && p.curve(LfoVowel).size() == 2, "sorted, what stands outside the phrase left out");
			ok &= check(p.noteAt(5.0)->note == 50 && p.noteAt(1.0)->note == 48 && p.noteAt(6.0) == nullptr && p.nextChange(1.0) == 4.0 &&
							p.nextChange(4.5) == 6.0 && p.nextChange(12.0) == 16.0,
						"the last note started sounds, and the next change is found");
			ok &= check(p.fold(15.0) == 15.0 && p.fold(16.0) == 8.0 && p.fold(1000003.0) == 11.0, "a partial loop, one million quarters later too");
			p.loop = false;
			ok &= check(p.fold(31.0) == 31.0 && p.fold(33.0) < 0.0, "without a loop the phrase ends");
			ok &= check(std::abs(Phrase::valueAt(p.curve(LfoVowel), 4.0, false) - 0.5f) < 1e-6f && Phrase::valueAt(p.curve(LfoVowel), 4.0, true) == 0.0f,
						"curves are continuous, switches hold");
			p.curve(LfoVowel)[0].bend = 1.0f;
			ok &= check(Phrase::valueAt(p.curve(LfoVowel), 4.0, false) > 0.9f && Phrase::valueAt(p.curve(LfoVowel), 7.9999, false) > 0.999f, "a bent segment keeps its ends");
			bool roundTrip = true;
			for (int t = LfoNone + 1; t < LfoRateBase; ++t)
				for (float v : {0.0f, 0.25f, 0.7f, 1.0f})
					roundTrip &= std::abs(GestureTargets::travel(t, GestureTargets::value(t, v)) - v) < 1e-3f;
			return check(roundTrip, "every knob's travel and value convert both ways") && ok;
		}

		bool playing()
		{
			bool ok = true;
			Phrase phrase = drone(8.0);
			phrase.notes = {{0.5, 1.0, 36, 0.8f}, {2.0, 2.0, 36, 0.8f}, {3.5, 2.0, 43, 0.8f}};
			phrase.curve(LfoVowel) = {{0.0, 0.1f}, {4.0, 0.9f}, {8.0, 0.1f}};
			std::vector<std::vector<float>> takes;
			for (int block : {64, 480, 1777})
			{
				Stage stage("Didgeridoo");
				stage.data->phrases.set(0, 0, phrase);
				takes.push_back(stage.play(0.0, 8.0, block, block == 480));
				if (block == 480)
					ok &= check(stage.allocations == 0, "playing a phrase allocates nothing");
			}
			float apart = 0.0f;
			for (size_t i = 0; i < takes[0].size(); ++i)
				apart = std::max({apart, std::abs(takes[0][i] - takes[1][i]), std::abs(takes[0][i] - takes[2][i])});
			std::printf("    largest difference between block sizes %.1e\n", apart);
			ok &= check(apart < 1e-4f, "the same notes and curves at 64, 480 and 1777 samples a block");
			ok &= check(rmsDb(takes[0], 0.0, 0.49) < -200.0 && rmsDb(takes[0], 0.8, 1.4) > -40.0 && rmsDb(takes[0], 7.0, 8.0) < rmsDb(takes[0], 4.0, 5.0) - 20.0,
						"notes start and stop where they are written");

			Stage stage("Didgeridoo");
			phrase.curve(LfoVowel) = {{0.0, 0.9f}};
			stage.data->phrases.set(0, 0, phrase);
			const auto still = stage.play(0.0, 8.0, 480);
			float moved = 0.0f;
			for (size_t i = 0; i < still.size(); ++i)
				moved = std::max(moved, std::abs(still[i] - takes[1][i]));
			return check(moved > 0.01f, "the curve is heard") && ok;
		}

		// The breath never stops at the loop's seam, however many times it turns; a seek lands in the held note.
		bool droneAndSeek()
		{
			Stage stage("Didgeridoo");
			stage.data->phrases.set(0, 0, drone(4.0));
			const auto out = stage.play(0.0, 24.0, 512);
			double quietest = 0.0;
			for (double q = 2.0; q < 24.0; q += 0.05)
				quietest = std::min(quietest, rmsDb(out, q, q + 0.05) - rmsDb(out, 2.0, 24.0));
			std::printf("    drone over six loops, quietest 25 ms %.1f dB\n", quietest);
			bool ok = check(quietest > -9.0, "a drone goes through its loop without a new attack");

			Stage late("Didgeridoo");
			late.data->phrases.set(0, 0, drone(400.0));
			ok &= check(rmsDb(late.play(333.25, 2.0, 512), 1.0, 2.0) > -40.0, "a transport started in bar 84 finds the held note");

			Stage off("Didgeridoo");
			auto muted = drone(4.0);
			muted.enabled = false;
			off.data->phrases.set(0, 0, muted);
			return check(rmsDb(off.play(0.0, 2.0, 512), 0.0, 2.0) < -200.0, "a phrase turned off leaves the track to its steps") && ok;
		}

		bool session()
		{
			auto data = std::make_unique<SequencerData>();
			auto phrase = drone(100.0);
			phrase.loop = false;
			phrase.loopStart = 12.0;
			phrase.loopEnd = 20.0;
			phrase.curve(LfoMouth) = {{0.0, 0.25f, 0.5f}, {33.333333, 1.0f}};
			phrase.curve(LfoToot) = {{8.0, 1.0f}, {9.0, 0.0f}};
			data->phrases.set(5, 2, phrase);
			phrase.arrange();
			auto back = std::make_unique<SequencerData>();
			back->fromXml(*data->toXml());
			bool ok = check(back->phrases.get(5, 2) && *back->phrases.get(5, 2) == phrase && !back->phrases.get(5, 1), "a session keeps the phrases");
			const auto copied = PatternBank::copy(*back, 5);
			PatternBank::paste(*back, 9, copied);
			ok &= check(back->phrases.enabled(9, 2) && back->isEdited(9), "copying a pattern copies its phrases");
			back->resetPattern(9);
			return check(!back->phrases.get(9, 2) && !back->isEdited(9), "resetting a pattern forgets them") && ok;
		}

		// A writer replaces the phrase while a reader walks it: every value read belongs to a single phrase.
		bool exchange()
		{
			PhraseBank bank;
			std::atomic<bool> done{false}, torn{false};
			const auto uniform = [](float v)
			{
				Phrase p;
				p.enabled = true;
				for (int i = 0; i < 200; ++i)
					p.curve(LfoVowel).push_back({i * 0.05, v});
				return p;
			};
			bank.set(0, 0, uniform(0.0f));
			std::thread reader([&]
							   {
				while (!done.load())
				{
					const auto *p = bank.acquire(0, 0);
					for (const auto &point : p->curve(LfoVowel))
						if (point.value != p->curve(LfoVowel)[0].value)
							torn.store(true);
				} });
			for (int i = 0; i < 4000; ++i)
				bank.set(0, 0, uniform(static_cast<float>(i % 7) / 7.0f));
			done.store(true);
			reader.join();
			return check(!torn.load(), "a phrase edited while it plays is read whole");
		}
	}

	bool PhraseTest::run()
	{
		bool ok = geometry();
		ok &= playing();
		ok &= droneAndSeek();
		ok &= session();
		return exchange() && ok;
	}
}
