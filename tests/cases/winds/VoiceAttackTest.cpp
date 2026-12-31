// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/VoiceAttackTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <future>
#include <vector>
#include "support/reference/TestConstants.hpp"
#include "support/render/OfflineRenderer.h"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Sound = std::vector<double>;

		constexpr double KEY = 0.2, SECOND_KEY = 1.0, SECONDS = 2.0; // s
		constexpr double FIRST_INSTANT = 0.006, STROKE = 0.014, BLOCKS = 0.006; // s, the last one before the key is heard: the block it falls in
		constexpr double SUDDEN = 0.0015; // of the steepest of the held voice. An angle in the pressure gave 0.002 to 0.092.
		constexpr double CROWD = 8.0;	  // dB over the held section. Three voices on the very same instant gave 13.7.

		struct Voice { const char *preset; int key; };
		constexpr Voice VOICES[] = {{"Man Singer", 50}, {"Woman Singer", 62}, {"Children Choir", 67}, {"Kargyraa", 43}, {"Mongolian Throat", 43}};
		struct Hand { float first, then; };
		constexpr Hand HANDS[] = {{0.2f, 1.0f}, {0.4f, 0.8f}, {1.0f, 0.3f}};
		constexpr double BELLIES[] = {0.0, 35.0, 100.0};
		constexpr int PLACES = 5; // in the period of the folds, where the second key may fall

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		// Nothing of the room, which would hide an instant.
		Sound sing(const Voice &voice, double belly, const std::vector<ScenarioEvent> &events)
		{
			RenderScenario scenario;
			scenario.durationSeconds = SECONDS;
			scenario.parameterOverrides = PresetSound::load(voice.preset);
			scenario.parameterOverrides.emplace_back("coup_room_on", 0.0f);
			scenario.parameterOverrides.emplace_back("m1_voice_belly", static_cast<float>(belly));
			scenario.events = events;
			const auto audio = OfflineRenderer().render(scenario);
			Sound left(audio.size() / 2);
			for (std::size_t i = 0; i < left.size(); ++i)
				left[i] = audio[2 * i];
			return left;
		}

		std::size_t at(double seconds) { return static_cast<std::size_t>(seconds * DEFAULT_SAMPLE_RATE); }

		// How sharply it turns, at its worst: what an ear takes for a click.
		double steepest(const Sound &x, double from, double to)
		{
			double most = 0.0;
			for (auto i = at(from); i < at(to); ++i)
				most = std::max(most, std::abs(x[i + 1] - 2.0 * x[i] + x[i - 1]));
			return most;
		}

		double level(const Sound &x, double from, double to)
		{
			double sum = 0.0;
			for (auto i = at(from); i < at(to); ++i)
				sum += x[i] * x[i];
			return 10.0 * std::log10(sum / static_cast<double>(at(to) - at(from)) + 1e-30);
		}

		bool begins(const Voice &voice)
		{
			double worst = 0.0;
			for (const float strength : {0.1f, 0.4f, 1.0f})
			{
				const auto x = sing(voice, 35.0, {ScenarioEvent::noteOn(KEY, voice.key, strength)});
				worst = std::max(worst, steepest(x, KEY - BLOCKS, KEY + FIRST_INSTANT) / steepest(x, 1.0, 1.9));
			}
			std::printf("  %s: the first instants turn %.5f times as sharply as the voice\n", voice.preset, worst);
			return check(worst < SUDDEN, "the breath grows from nothing");
		}

		// The same key, struck harder or softer while it still sings.
		bool againUnderTheHand(const Voice &voice)
		{
			std::vector<std::future<double>> parts;
			for (const double belly : BELLIES)
				parts.push_back(std::async(std::launch::async, [&voice, belly]
				{
					double worst = 0.0;
					for (const auto &hand : HANDS)
						for (int place = 0; place < PLACES; ++place)
						{
							const double again = SECOND_KEY + 0.0017 * place;
							const auto x = sing(voice, belly, {ScenarioEvent::noteOn(KEY, voice.key, hand.first), ScenarioEvent::noteOn(again, voice.key, hand.then)});
							worst = std::max(worst, steepest(x, again - BLOCKS, again + STROKE) / std::max(steepest(x, 0.6, 0.95), steepest(x, 1.1, 1.9)));
						}
					return worst;
				}));
			double worst = 0.0;
			for (auto &part : parts)
				worst = std::max(worst, part.get());
			std::printf("  %s: struck again, it turns %.2f times as sharply as the voice\n", voice.preset, worst);
			return check(worst < 1.0, "a note struck again is never steeper than the voice");
		}

		// Someone answers the key at once, the others come in around them.
		bool comesInOneByOne()
		{
			double over = 0.0, first = 0.0;
			constexpr int KEYS[] = {60, 64, 67, 71};
			for (const int key : KEYS)
			{
				const auto x = sing({"Children Choir", key}, 35.0, {ScenarioEvent::noteOn(KEY, key, 1.0f)});
				const double held = level(x, 1.0, 1.9);
				double top = -200.0;
				for (double t = 0.03; t < 0.3; t += 0.01)
					top = std::max(top, level(x, KEY + t, KEY + t + 0.01));
				over += (top - held) / std::size(KEYS);
				first += (level(x, KEY + 0.05, KEY + 0.09) - held) / std::size(KEYS);
			}
			std::printf("  Children Choir, as hard as can be: %+.1f dB over the held voices as they come in, %+.1f dB after 50 ms\n", over, first);
			return check(over < CROWD, "a section does not burst in on one instant") & check(first > -12.0, "and the key is answered at once");
		}
	}

	bool VoiceAttackTest::run()
	{
		bool ok = true;
		for (const auto &voice : VOICES)
			ok &= begins(voice) & againUnderTheHand(voice);
		return ok & comesInOneByOne();
	}
}
