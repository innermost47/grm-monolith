// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/midi/TouchTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/midi/TouchConstants.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool TouchTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};
		constexpr int KEY = 60;
		auto model = std::make_unique<Model>();
		auto engine = std::make_unique<Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		// Module 1 as asked, module 2 a bar struck on press when `second`.
		const auto load = [&](int geom, int exciter, bool onRelease, double damper, bool second)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_geom") = static_cast<float>(geom);
			settings.values.at("m1_exciter") = static_cast<float>(exciter);
			settings.values.at("m1_release") = static_cast<float>(damper);
			settings.values.at("m1_" + std::string(touch::TRIGGER_ID)) = onRelease ? 1.0f : 0.0f;
			settings.values.at("m2_geom") = static_cast<float>(second ? GEOM_BAR : GEOM_OFF);
			settings.values.at("m2_exciter") = ExciterStrike;
			settings.values.at("coup_1_2") = 0.0f;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			engine->updateModel(*model);
			engine->reset();
			engine->setPressure(0.0);
			engine->setSustainPedal(false);
			return true;
		};
		juce::AudioBuffer<float> block(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
		// Loudest of the two modules, before the mixer's room and compressor.
		struct Level
		{
			float first, second;
		};
		const auto listen = [&](double seconds)
		{
			Level level{};
			for (int i = 0; i < static_cast<int>(seconds * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE); ++i)
			{
				block.clear();
				engine->render(block);
				level.first = std::max(level.first, engine->getModulePeakL(0));
				level.second = std::max(level.second, engine->getModulePeakL(1));
			}
			return level;
		};

		if (!load(GEOM_STRING, ExciterPluck, true, 0.0, true))
			return check(false, "plucked on release"), false;
		engine->noteOn(KEY, 0.8f);
		auto level = listen(0.3);
		check(level.first == 0.0f && level.second > 0.0f, "going down, the key plays the other module only");
		engine->noteOff(KEY);
		const float struck = listen(0.1).first;
		check(struck > 0.0f, "coming back up, it plays the module that waits");
		check(listen(0.5).first > 0.1f * struck, "with no damper, the stroke rings on");
		engine->noteOff(KEY);
		engine->reset();
		engine->noteOff(KEY);
		check(listen(0.1).first == 0.0f, "a key that was not down plays nothing");

		// Alone, long after the press: no voice is left to carry it.
		load(GEOM_STRING, ExciterPluck, true, 0.5, false);
		engine->noteOn(KEY, 0.8f);
		check(listen(3.0).first == 0.0f, "alone, the key stays silent while held");
		engine->noteOff(KEY, 0.9f);
		const float loud = listen(0.1).first;
		const float damped = (listen(0.4), listen(0.1).first);
		load(GEOM_STRING, ExciterPluck, true, 0.5, false);
		engine->noteOn(KEY, 0.8f);
		engine->noteOff(KEY, 0.2f);
		const float soft = listen(0.1).first;
		std::printf("  lifted fast %.4f, slowly %.4f, after the damper %.5f\n", loud, soft, damped);
		check(loud > 2.0f * soft && soft > 0.0f, "the speed of the lift sets the stroke");

		load(GEOM_STRING, ExciterPluck, true, 0.5, false);
		engine->setSustainPedal(true);
		engine->noteOn(KEY, 0.8f);
		engine->noteOff(KEY, 0.9f);
		listen(0.5);
		const float pedalled = listen(0.1).first;
		engine->setSustainPedal(false);
		listen(0.4);
		const float lifted = listen(0.1).first;
		std::printf("  pedal down %.4f, then up %.5f\n", pedalled, lifted);
		check(pedalled > 3.0f * damped && lifted < 0.3f * pedalled, "the pedal holds it, and lets it go");

		// A bow plays for a moment, then stops by itself.
		load(GEOM_STRING, ExciterBow, true, 0.5, false);
		engine->noteOn(KEY, 0.8f);
		engine->noteOff(KEY);
		const float bowed = listen(0.3).first;
		listen(2.0);
		check(bowed > 0.0f && listen(0.1).first < 0.01f * bowed, "a sustained exciter never hangs");

		// Aftertouch: on held notes, on the driving exciters only, back to the same level.
		for (const int exciter : {static_cast<int>(ExciterBow), static_cast<int>(ExciterPluck)})
		{
			load(GEOM_STRING, exciter, false, 0.5, false);
			engine->noteOn(KEY, 0.6f);
			listen(1.0);
			const float before = listen(0.2).first;
			engine->setPressure(1.0);
			listen(0.5);
			const float pressed = listen(0.2).first;
			std::printf("  aftertouch: %.4f to %.4f\n", before, pressed);
			if (exciter == ExciterBow)
				check(pressed > 1.15f * before, "pressing a held key presses the bow");
			else
				check(pressed < before, "a plucked string keeps dying away");
		}
		load(GEOM_STRING, ExciterBow, false, 0.5, false);
		engine->noteOn(KEY, 0.6f);
		listen(1.0);
		const float before = listen(0.2).first;
		engine->setKeyPressure(KEY + 1, 1.0);
		listen(0.5);
		const float same = listen(0.2).first;
		engine->setKeyPressure(KEY, 1.0);
		listen(0.5);
		check(std::abs(same / before - 1.0f) < 0.1f && listen(0.2).first > 1.15f * before, "a key's own aftertouch presses that key alone");

		// The weight of the keys, on the module that has it and nowhere else, and never on what is written.
		const auto weighed = [&](double weight, float velocity, bool written)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_" + std::string(touch::WEIGHT_ID)) = static_cast<float>(weight);
			settings.values.at("m2_geom") = GEOM_BAR;
			settings.values.at("coup_1_2") = 0.0f;
			NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
			engine->updateModel(*model);
			engine->reset();
			written ? engine->pressSequencerKey(0, KEY, velocity, -1.0f) : engine->noteOn(KEY, velocity);
			return listen(0.3);
		};
		weighed(0.0, 0.5f, false); // the first one finds the bodies as the scenes above left them
		const auto plain = weighed(0.0, 0.5f, false), heavy = weighed(100.0, 0.5f, false), light = weighed(-100.0, 0.5f, false), quarter = weighed(0.0, 0.25f, false);
		std::printf("  a key struck at one half: %.4f, heavy %.4f, light %.4f; at a quarter %.4f\n", plain.first, heavy.first, light.first, quarter.first);
		check(heavy.first == quarter.first && light.first > plain.first, "a heavy key asks for more, a light one for less");
		std::printf("  the other module: %.6f, %.6f, %.6f\n", plain.second, heavy.second, light.second);
		check(heavy.second == plain.second && light.second == plain.second, "on its own module only");
		check(weighed(100.0, 1.0f, false).first == weighed(0.0, 1.0f, false).first, "the hardest stroke stays the hardest");
		check(weighed(100.0, 0.5f, true).first == weighed(0.0, 0.5f, true).first, "what is written keeps its strength");
		return ok;
	}
}
