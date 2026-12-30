// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/changes/SafetyNetTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <limits>
#include <memory>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/engine/ModularVoice.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/reference/TestConstants.hpp"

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
		constexpr float MIN_SHARE_OF_HEALTHY = 0.89f; // the others' level against their own without the broken module: within 1 dB, never ducked
		constexpr double LOUD_STRIKE_SECONDS = 0.5;
		constexpr double LOUD_TAIL_SECONDS = 0.1;
		constexpr double FORMER_LIMIT = 1.0e3; // the limit that silenced loud, healthy strikes (preset "Broken")
		constexpr double LOUD_AUDIBLE = 1.0;	  // module output, the strike peaks four decades above

		struct Listening
		{
			bool finite = true;
			float tailMaster = 0.0f; // last TAIL_SECONDS
			float tailBroken = 0.0f; // the broken module's meter, last TAIL_SECONDS
		};

		std::unique_ptr<Model> defaultModel()
		{
			auto model = std::make_unique<Model>();
			NetworkSolver::solve(ParameterRegistry::defaults(), DEFAULT_SAMPLE_RATE, *model);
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

		Listening playChord(const Model &model)
		{
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			engine->updateModel(model);
			for (int note : CHORD)
				engine->noteOn(note, VELOCITY);
			return listen(*engine, RENDER_SECONDS);
		}

		// Plays the chord on a model broken by `breakIt` in a way the solver never lets through: the others play on
		// at their level (what the broken module fed the room and the output stage is cleared, nothing ducks them).
		bool brokenModule(const char *what, const std::function<void(BodyModuleParams &)> &breakIt)
		{
			// What the others play without the broken module: their level, which nothing may duck.
			const auto alone = defaultModel(), model = defaultModel();
			alone->modules[BROKEN_MODULE].outMix = 0.0;
			const float healthy = playChord(*alone).tailMaster;
			breakIt(model->modules[BROKEN_MODULE]);
			const Listening l = playChord(*model);
			const bool ok = l.finite && l.tailMaster > MIN_SHARE_OF_HEALTHY * healthy && l.tailBroken == 0.0f;
			std::printf("[%s] %s: output %s, the others still play (%.3f, %.3f without the broken module), the broken module silenced (%.1e)\n",
						ok ? "PASS" : "FAIL", what, l.finite ? "finite" : "NOT FINITE", l.tailMaster, healthy, l.tailBroken);
			return ok;
		}

		bool invalidLossRecovery()
		{
			auto model = std::make_unique<Model>();
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_shape") = 1.0f;
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			auto &p = model->modules[HEALTHY_MODULE];
			const auto *map = &model->noteMaps[HEALTHY_MODULE];
			const double validLoss = p.loss;
			const double dt = 1.0 / DEFAULT_SAMPLE_RATE;
			ResonatorBank bank;
			auto update = [&](double loss)
			{
				p.loss = loss;
				bank.setup(p, A4_FREQUENCY, DEFAULT_SAMPLE_RATE, true, map);
			};
			for (double bad : {-validLoss, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()})
			{
				bank.setup(p, A4_FREQUENCY, DEFAULT_SAMPLE_RATE, false, map);
				bank.tick(1.0, 0.0, dt);
				if (!(bank.bridgeWeight() > 0.0 && bank.transverseEnergy(dt) > 0.0))
					return false;
				update(bad);
				if (bank.bridgeWeight() != 0.0 || bank.transverseEnergy(dt) != 0.0 || bank.tick(1.0, 0.0, dt) != 0.0)
					return false;
				update(validLoss);
				if (bank.tick(0.0, 0.0, dt) != 0.0 || !(bank.bridgeWeight() > 0.0))
					return false;
				bank.tick(1.0, 0.0, dt);
				if (!(bank.transverseEnergy(dt) > 0.0))
					return false;
			}
			return true;
		}

		// A healthy body struck as hard as the knobs allow (full force and hardness, minimum loss, snares on, velocity
		// 1) is far louder than any other note, yet it must ring on: the net only catches divergence.
		bool loudStrikeRingsOn()
		{
			auto settings = ParameterRegistry::defaults();
			settings.values["m1_geom"] = static_cast<float>(GEOM_MEMBRANE);
			settings.values["m1_exciter"] = static_cast<float>(ExciterStrike);
			settings.values["m1_keytrack"] = 0.0f;
			settings.values["m1_force"] = static_cast<float>(PARAM_FORCE_MAX);
			settings.values["m1_hardness"] = 1.0f;
			settings.values["m1_loss"] = static_cast<float>(PARAM_LOSS_MIN);
			settings.values["m1_snares"] = 1.0f;
			auto model = std::make_unique<Model>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			auto voice = std::make_unique<ModularVoice>();
			voice->arm(*model, DEFAULT_SAMPLE_RATE);
			voice->triggerModule(0, CHORD[0], 1.0, *model, DEFAULT_SAMPLE_RATE);
			const int samples = static_cast<int>(LOUD_STRIKE_SECONDS * DEFAULT_SAMPLE_RATE);
			const int tailFrom = samples - static_cast<int>(LOUD_TAIL_SECONDS * DEFAULT_SAMPLE_RATE);
			double peak = 0.0, tail = 0.0;
			for (int i = 0; i < samples; ++i)
			{
				voice->tick(*model);
				const double out = std::abs(voice->getModuleOutputLeft(0));
				peak = std::max(peak, out);
				if (i >= tailFrom)
					tail = std::max(tail, out);
			}
			const bool ok = peak > FORMER_LIMIT && tail > LOUD_AUDIBLE;
			std::printf("[%s] loudest healthy strike: peak %.3g (beyond the former limit %.0f), still ringing after %.1f s (%.3g)\n",
						ok ? "PASS" : "FAIL", peak, FORMER_LIMIT, LOUD_STRIKE_SECONDS, tail);
			return ok;
		}

		// A room that turns every sample into NaN: silence while it lasts, sound again once the model is sane.
		bool poisonedRoom()
		{
			const auto poisoned = defaultModel();
			poisoned->room.wet = std::numeric_limits<double>::quiet_NaN();
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			engine->updateModel(*poisoned);
			for (int note : CHORD)
				engine->noteOn(note, VELOCITY);
			const Listening during = listen(*engine, RENDER_SECONDS);

			engine->updateModel(*defaultModel());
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
		ok &= invalidLossRecovery();
		ok &= loudStrikeRingsOn();
		return ok;
	}
}
