// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/SafetyNetTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <memory>
#include "core/CoreConstants.hpp"
#include "core/Engine.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double RENDER_SECONDS = 1.0;
		constexpr double TAIL_SECONDS = 0.25;
		constexpr int CHORD[] = {48, 55, 60};
		constexpr float VELOCITY = 0.8f;
		constexpr int HEALTHY_MODULE = 0; // the default string
		constexpr int BROKEN_MODULE = 1;  // the default plate, broken on purpose
		constexpr float AUDIBLE = 1e-3f;

		struct Listening
		{
			bool finite = true;
			float tailMaster = 0.0f; // last TAIL_SECONDS
			float tailBroken = 0.0f; // the broken module's meter, last TAIL_SECONDS
		};

		Model defaultModel()
		{
			Model model;
			NetworkSolver::solve(ParameterRegistry::defaults(), DEFAULT_SAMPLE_RATE, model);
			return model;
		}

		Listening listen(Engine &engine, double seconds)
		{
			juce::AudioBuffer<float> buffer(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
			const int blocks = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE);
			const int tailFrom = blocks - static_cast<int>(TAIL_SECONDS * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE);
			Listening l;
			for (int b = 0; b < blocks; ++b)
			{
				buffer.clear();
				engine.render(buffer);
				for (int ch = 0; ch < RENDER_CHANNELS; ++ch)
					for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
						l.finite &= std::isfinite(buffer.getSample(ch, i));
				if (b >= tailFrom)
				{
					l.tailMaster = std::max({l.tailMaster, engine.getMasterPeakL(), engine.getMasterPeakR()});
					l.tailBroken = std::max({l.tailBroken, engine.getModulePeakL(BROKEN_MODULE), engine.getModulePeakR(BROKEN_MODULE)});
				}
			}
			return l;
		}

		// Plays the chord on a model broken by `breakIt` in a way the solver never lets through.
		bool brokenModule(const char *what, const std::function<void(BodyModuleParams &)> &breakIt)
		{
			Model model = defaultModel();
			breakIt(model.modules[BROKEN_MODULE]);
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			engine->updateModel(model);
			for (int note : CHORD)
				engine->noteOn(note, VELOCITY);
			const Listening l = listen(*engine, RENDER_SECONDS);
			const bool ok = l.finite && l.tailMaster > AUDIBLE && l.tailBroken == 0.0f;
			std::printf("[%s] %s: output %s, the others still play (%.3f), the broken module silenced (%.1e)\n", ok ? "PASS" : "FAIL",
						what, l.finite ? "finite" : "NOT FINITE", l.tailMaster, l.tailBroken);
			return ok;
		}

		// A room that turns every sample into NaN: silence while it lasts, sound again once the model is sane.
		bool poisonedRoom()
		{
			Model poisoned = defaultModel();
			poisoned.room.wet = std::numeric_limits<double>::quiet_NaN();
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			engine->updateModel(poisoned);
			for (int note : CHORD)
				engine->noteOn(note, VELOCITY);
			const Listening during = listen(*engine, RENDER_SECONDS);

			engine->updateModel(defaultModel());
			for (int note : CHORD)
				engine->noteOn(note, VELOCITY);
			const Listening after = listen(*engine, RENDER_SECONDS);
			const bool ok = during.finite && after.finite && after.tailMaster > AUDIBLE;
			std::printf("[%s] poisoned room: output %s, sound back once the room is sane (%.3f)\n", ok ? "PASS" : "FAIL",
						during.finite && after.finite ? "finite" : "NOT FINITE", after.tailMaster);
			return ok;
		}
	}

	bool SafetyNetTest::run()
	{
		bool ok = brokenModule("diverging body (negative loss)", [](BodyModuleParams &p)
							   { p.loss = -0.02; });
		ok &= brokenModule("exciter force not a number", [](BodyModuleParams &p)
						   { p.force = std::numeric_limits<double>::quiet_NaN(); });
		ok &= poisonedRoom();
		return ok;
	}
}
