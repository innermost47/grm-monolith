// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/KeyBreathTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <memory>
#include <random>
#include <vector>
#include "core/bodies/NetworkSolver.h"
#include "core/engine/Engine.h"
#include "core/modules/ParameterRegistry.h"
#include "core/player/BreathConstants.hpp"
#include "support/reference/TestConstants.hpp"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int BLOCK = 128;
		constexpr double STEP = BLOCK / DEFAULT_SAMPLE_RATE;
		constexpr double ATTACK = 0.2, HEARD_FROM = 0.04; // s, of a note that no breath may touch: half of it when it is shorter than twice that
		// dB under the quietest note of a player who never breathes, each against the mean of its key. The voices of a section begin apart
		// and beat: for a moment they may nearly cancel, 9 dB under that mean, without anyone being short of air.
		constexpr double QUIET = 12.0;
		constexpr int KEYS = 8;		   // that a phrase goes through

		// How the keys are played: s, held and let go. A gap below zero ties each note to the next.
		struct Way { const char *name; double held, gap; int notes; };
		constexpr Way WAYS[] = {{"quick", 0.18, 0.07, 80}, {"detached", 0.35, 0.15, 60}, {"slow", 1.6, 0.6, 16}, {"tied", 0.5, -0.03, 60}, {"trilled", 0.12, -0.03, 150}};
		struct Case { const char *preset; int key; int habit; bool plays; }; // `plays`: the sequencer runs, on 120 BPM

		struct Note { double level = 0.0, breathing = 0.0, breathingLate = 0.0; }; // dB; s in the attack, and after it

		std::vector<Note> play(const Case &one, const Way &way, int habit)
		{
			Settings settings = ParameterRegistry::defaults();
			for (const auto &[id, value] : PresetSound::load(one.preset))
				settings.values[id] = value;
			settings.values["m1_breathing"] = static_cast<float>(habit);
			auto model = std::make_unique<Model>();
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, BLOCK);
			NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
			engine->updateModel(*model);
			juce::AudioBuffer<float> block(RENDER_CHANNELS, BLOCK);
			TransportState transport;
			transport.playing = one.plays;
			std::minstd_rand random(5);
			std::uniform_real_distribution<double> human(0.8, 1.25);
			struct Press { double at, until; int key; };
			std::vector<Press> presses;
			double at = 0.1;
			for (int n = 0; n < way.notes; ++n)
			{
				const double held = way.held * human(random);
				presses.push_back({at, held + at - std::min(0.0, way.gap), one.key + n * 5 % KEYS});
				at += held + std::max(0.0, way.gap) * human(random);
			}
			std::vector<Note> notes(presses.size());
			std::vector<double> power(presses.size()), heard(presses.size());
			std::size_t down = 0, up = 0;
			for (double t = 0.0; t < at + 0.1; t += STEP)
			{
				for (; down < presses.size() && presses[down].at <= t; ++down)
					engine->noteOn(presses[down].key, 0.8f);
				for (; up < down && presses[up].until <= t; ++up)
					engine->noteOff(presses[up].key);
				transport.ppq = one.plays ? t * 2.0 : 0.0;
				engine->beginBlock(transport);
				block.clear();
				engine->renderRange(block, 0, BLOCK);
				engine->endBlock();
				if (down == 0)
					continue;
				const auto &now = presses[down - 1];
				const double since = t - now.at, level = block.getRMSLevel(0, 0, BLOCK);
				if (t >= now.until)
					continue;
				if (engine->shown().breath(0).inhaling)
					(since < std::min(ATTACK, 0.5 * (now.until - now.at)) ? notes[down - 1].breathing : notes[down - 1].breathingLate) += STEP;
				if (since > HEARD_FROM && since < ATTACK)
				{
					power[down - 1] += level * level;
					heard[down - 1] += 1.0;
				}
			}
			for (std::size_t n = 0; n < notes.size(); ++n)
				notes[n].level = 10.0 * std::log10(power[n] / std::max(1.0, heard[n]) + 1e-12);
			return notes;
		}

		bool sounds(const Case &one, const Way &way)
		{
			auto endless = std::async(std::launch::async, [&] { return play(one, way, EndlessBreath); });
			const auto now = play(one, way, one.habit), usual = endless.get();
			double same[KEYS] = {}, played[KEYS] = {};
			for (std::size_t n = 0; n < usual.size(); ++n)
			{
				same[n * 5 % KEYS] += std::pow(10.0, 0.1 * usual[n].level);
				played[n * 5 % KEYS] += 1.0;
			}
			const auto over = [&](const std::vector<Note> &notes, std::size_t n)
			{
				const auto key = n * 5 % KEYS;
				return notes[n].level - 10.0 * std::log10(same[key] / played[key]);
			};
			double beats = 0.0;
			for (std::size_t n = 0; n < usual.size(); ++n)
				beats = std::min(beats, over(usual, n));
			int swallowed = 0, quiet = 0, cut = 0;
			double least = 0.0;
			for (std::size_t n = 0; n < now.size(); ++n)
			{
				swallowed += now[n].breathing > 0.03;
				cut += now[n].breathingLate > 0.03;
				quiet += over(now, n) < beats - QUIET;
				least = std::min(least, over(now, n));
			}
			const bool ok = swallowed == 0 && quiet == 0;
			std::printf("  [%s] %s, %s, %s, %s: of %d notes, a breath in the attack of %d, too quiet %d (%.1f dB at worst, %.1f for who never breathes), a breath later in %d\n", ok ? "ok" : "FAIL", one.preset,
				breath::NAMES[one.habit], one.plays ? "playing" : "stopped", way.name, way.notes, swallowed, quiet, least, beats, cut);
			return ok;
		}
	}

	bool KeyBreathTest::run()
	{
		constexpr Case CASES[] = {{"Man Singer", 50, CircularBreath, false}, {"Man Singer", 50, CircularBreath, true}, {"Man Singer", 50, RunsOut, false},
			{"Children Choir", 64, CircularBreath, false}, {"Kargyraa", 43, CircularBreath, false}, {"Bansuri", 69, RunsOut, false}, {"Clarinet", 62, RunsOut, false}};
		bool ok = true;
		for (const auto &one : CASES)
			for (const auto &way : WAYS)
				ok &= sounds(one, way);
		return ok;
	}
}
