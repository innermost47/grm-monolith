// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/midi/NoteDelayTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/engine/Engine.h"
#include "core/midi/KeyDelay.h"
#include "core/engine/KeyboardVoices.h"
#include "core/bodies/NetworkSolver.h"
#include "core/midi/NoteDelayConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool NoteDelayTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};

		// The queue alone: soonest first, a lift behind its press, events of one key never overtaking each other.
		auto delays = std::make_unique<KeyDelay>();
		DelayedKey event;
		check(!delays->press(0, 60, 1.0f, 0) && !delays->lift(0, 60, 0.5f) && !delays->pop(event), "without a delay nothing waits");
		delays->press(1, 60, 0.2f, 10); // soft, then lifted, then struck hard at once
		delays->lift(1, 60, -1.0f);
		check(delays->press(1, 60, 1.0f, 0), "a new stroke waits behind the last one of its key");
		delays->press(2, 61, 0.5f, 4);
		int taken = 0, first = -1;
		bool ordered = true;
		const bool presses[] = {true, true, false, true};
		for (int t = 0; t <= 10; ++t)
		{
			while (delays->pop(event))
			{
				if (taken == 0)
					first = t;
				ordered &= taken < 4 && event.press == presses[taken] && event.module == (taken == 0 ? 2 : 1) && t == (taken == 0 ? 4 : 10);
				++taken;
			}
			delays->advance();
		}
		check(taken == 4 && first == 4 && ordered, "keys come out in order, none is lost");

		constexpr int KEY = 60, STEP = 32;
		constexpr double DELAY_MS = 80.0;
		auto model = std::make_unique<Model>();
		auto engine = std::make_unique<Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, STEP);
		// Module 1 delayed, module 2 a bar that answers at once.
		const auto load = [&](int exciter, bool softer, bool onRelease)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_geom") = GEOM_STRING;
			settings.values.at("m1_exciter") = static_cast<float>(exciter);
			settings.values.at("m1_" + std::string(notedelay::TIME_ID)) = static_cast<float>(DELAY_MS);
			settings.values.at("m1_" + std::string(notedelay::SOFTER_ID)) = softer ? 1.0f : 0.0f;
			settings.values.at("m1_key_trigger") = onRelease ? 1.0f : 0.0f;
			settings.values.at("m2_geom") = GEOM_BAR;
			settings.values.at("m2_exciter") = ExciterStrike;
			settings.values.at("coup_1_2") = 0.0f;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			engine->updateModel(*model);
			engine->reset();
			return true;
		};
		juce::AudioBuffer<float> block(RENDER_CHANNELS, STEP);
		struct Heard
		{
			double onset[2] = {-1.0, -1.0}; // ms from the start of the listening
			float last = 0.0f;				// level of module 1 at the end
		};
		const auto listen = [&](double ms)
		{
			Heard heard;
			for (int i = 0; i < static_cast<int>(ms / 1000.0 * DEFAULT_SAMPLE_RATE / STEP); ++i)
			{
				block.clear();
				engine->render(block);
				for (int m = 0; m < 2; ++m)
					if (heard.onset[m] < 0.0 && engine->getModulePeakL(m) > 1e-5f)
						heard.onset[m] = 1000.0 * i * STEP / DEFAULT_SAMPLE_RATE;
				heard.last = engine->getModulePeakL(0);
			}
			return heard;
		};

		if (!load(ExciterPluck, false, false))
			return check(false, "solved"), false;
		engine->noteOn(KEY, 0.7f);
		auto heard = listen(200.0);
		std::printf("  onsets %.1f and %.1f ms\n", heard.onset[0], heard.onset[1]);
		check(std::abs(heard.onset[0] - heard.onset[1] - DELAY_MS) < 3.0, "the module answers after its delay, the other at once");

		load(ExciterPluck, true, false);
		engine->noteOn(KEY, 0.25f);
		heard = listen(200.0);
		const double soft = heard.onset[0] - heard.onset[1];
		load(ExciterPluck, true, false);
		engine->noteOn(KEY, 1.0f);
		heard = listen(200.0);
		const double hard = heard.onset[0] - heard.onset[1];
		std::printf("  by velocity: soft %.1f ms, full %.1f ms\n", soft, hard);
		check(std::abs(soft - 0.75 * DELAY_MS) < 3.0 && std::abs(hard) < 3.0, "the softer the key, the later");

		// A note shorter than the delay still sounds, whole, and stops.
		load(ExciterBow, false, false);
		engine->noteOn(KEY, 0.8f);
		check(listen(40.0).onset[0] < 0.0, "nothing before the delay");
		engine->noteOff(KEY);
		heard = listen(150.0);
		check(heard.onset[0] > 30.0 && heard.onset[0] < 60.0, "a note shorter than the delay still sounds");
		listen(3000.0);
		check(listen(50.0).last < 1e-4f, "and stops");

		load(ExciterPluck, false, true);
		engine->noteOn(KEY, 0.7f);
		check(listen(150.0).onset[0] < 0.0, "played on release, it waits for the key");
		engine->noteOff(KEY);
		check(std::abs(listen(150.0).onset[0] - DELAY_MS) < 4.0, "then for its delay");

		load(ExciterPluck, false, false);
		engine->noteOn(KEY, 0.7f);
		engine->reset();
		check(listen(150.0).onset[0] < 0.0, "a reset forgets the keys that were waiting");

		// The late module joins the voice the key opened: the bodies still ring together.
		auto voices = std::make_unique<KeyboardVoices>();
		const int slot = voices->attack(*model, KEY, 0.7, DEFAULT_SAMPLE_RATE, 2u);
		const bool alone = !(*voices)[slot].holdsModule(0) && (*voices)[slot].holdsModule(1);
		voices->attack(*model, KEY, 0.7, DEFAULT_SAMPLE_RATE, 1u, KeyboardVoices::Stroke::Late);
		check(alone && voices->size() == 1 && (*voices)[slot].holdsModule(0), "the late module joins the voice of its key");
		voices->attack(*model, KEY, 0.7, DEFAULT_SAMPLE_RATE, 1u, KeyboardVoices::Stroke::Late);
		check(voices->size() == 2, "a second stroke keeps the first ringing");
		return ok;
	}
}
