// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/gestures/GestureRoutesTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/gestures/GesturePlayer.h"
#include "core/gestures/GestureRouting.h"
#include "core/engine/ModularVoice.h"
#include "core/bodies/NetworkSolver.h"
#include "core/bodies/NoteMapSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/bodies/topologies/TopologyRegistry.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr std::array<bool, NUM_MODULES> ALL_ON = {true, true, true, true};
		constexpr double UP = 0.6, DOWN = -0.4;

		bool told(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		LfoParams &of(GestureRouting::Gestures &gestures, int module, int slot) { return gestures[static_cast<std::size_t>(GesturePlan::indexOf(module, slot))]; }

		// What a knob gets once the gestures have moved.
		double given(const GesturePlan &plan, const GesturePlayer &player, int module, int target)
		{
			for (int k = 0; k < plan.moved[static_cast<std::size_t>(module)]; ++k)
				if (const auto &knob = plan.knobs[static_cast<std::size_t>(module)][static_cast<std::size_t>(k)]; knob.target == target)
					return player.given(knob.source).value_or(0.0);
			return 0.0;
		}

		bool cascade()
		{
			GestureRouting::Gestures gestures;
			for (auto &gesture : gestures)
			{
				gesture.wave = LFO_SQUARE_WAVE;
				gesture.depth = 1.0;
			}
			// Beta's last raises Alpha's third from 1 to 8 Hz, which lowers Gamma's second to a quarter of its reach, which moves
			// Delta's pan, and half as much the other way Gamma's own.
			of(gestures, 1, 7).rate = 1.0;
			of(gestures, 1, 7).routes[0] = {0, LfoRateBase + 2, 1.0};
			of(gestures, 0, 2).rate = 1.0;
			of(gestures, 0, 2).routes[2] = {2, LfoDepthBase + 1, 1.0};
			of(gestures, 2, 1).depth = 0.75;
			of(gestures, 2, 1).routes[0] = {3, LfoPan, 1.0};
			of(gestures, 2, 1).routes[3] = {2, LfoPan, -0.5};
			GesturePlayer player;
			player.reset();
			const GestureRouting routing(gestures);
			const auto plan = routing.plan(ALL_ON);
			const auto settings = [&](int gesture) -> const LfoParams & { return gestures[static_cast<std::size_t>(gesture)]; };
			player.advance(plan, settings, 0.08, 0.0, 120.0, 4.0);
			bool ok = told(plan.count == 3 && given(plan, player, 3, LfoPan) == 0.25 && given(plan, player, 2, LfoPan) == -0.125, "three gestures in a row, over three modules, and two knobs moved apart");

			const auto free = [&](int module, int slot, int ofModule, int target) { return routing.available(GesturePlan::indexOf(module, slot), ofModule, target); };
			ok &= told(!free(0, 0, 3, LfoPan) && !free(0, 0, 0, LfoRateBase + 2) && free(0, 0, 0, LfoPan) && free(2, 1, 3, LfoPan), "a knob follows one gesture");
			ok &= told(!free(2, 1, 1, LfoDepthBase + 7) && !free(2, 1, 0, LfoRateBase + 2) && !free(3, 5, 3, LfoRateBase + 5) && free(0, 0, 0, LfoDepthBase + 2),
				"gestures never move each other in a circle, over any module");

			of(gestures, 2, 1).routes[1] = {1, LfoDepthBase + 7, 1.0};
			ok &= told(GestureRouting(gestures).plan(ALL_ON).reach[static_cast<std::size_t>(GesturePlan::indexOf(1, 7))].gesture < 0, "one that would close it is left out");

			const auto without = GestureRouting(gestures).plan({true, false, true, true});
			ok &= told(without.count == 2 && without.pace[2].gesture < 0, "a module that is off makes no gesture");
			return ok;
		}

		// Two modules: a plucked string, and a bar that is struck.
		std::unique_ptr<Model> duo()
		{
			auto model = std::make_unique<Model>();
			const int bodies[] = {GEOM_STRING, GEOM_BAR}, exciters[] = {ExciterPluck, ExciterStrike};
			for (int i = 0; i < 2; ++i)
			{
				auto &p = model->modules[i];
				p.geom = bodies[i];
				p.exciter = exciters[i];
				p.outMix = 1.0;
				p.keySpread = 0.0;
				NoteMapSolver::solve(*TopologyRegistry::forGeometry(p.geom), p, model->noteMaps[i]);
			}
			return model;
		}

		double difference(const Model &one, const Model &other, int module)
		{
			const auto a = std::make_unique<ModularVoice>(), b = std::make_unique<ModularVoice>();
			for (auto [voice, model] : {std::pair{a.get(), &one}, {b.get(), &other}})
			{
				voice->arm(*model, DEFAULT_SAMPLE_RATE);
				voice->triggerModule(module, A4_MIDI_NOTE, 1.0, *model, DEFAULT_SAMPLE_RATE);
			}
			double energy = 0.0, error = 0.0;
			for (int i = 0; i < 8 * RENDER_BLOCK_SIZE; ++i)
			{
				const double x = a->tick(one).left, y = b->tick(other).left;
				energy += y * y;
				error += (x - y) * (x - y);
			}
			return energy > 0.0 ? std::sqrt(error / energy) : 1.0;
		}

		// A gesture of the first module on the force and the hardness of `module`, against the same knobs turned by hand.
		bool matchesHand(int module)
		{
			auto moved = duo();
			auto turned = std::make_unique<Model>(*moved);
			auto &gesture = moved->modules[0].lfoAt(4);
			gesture.wave = LFO_SQUARE_WAVE;
			gesture.syncToBpm = true;
			gesture.depth = 0.5;
			gesture.routes[0] = {module, LfoForce, UP};
			gesture.routes[1] = {module, LfoHardness, DOWN};
			NetworkSolver::planGestures(*moved);
			auto &hand = turned->modules[module];
			hand.force *= 1.0 + LFO_RATIO_DEPTH * gesture.depth * UP;
			hand.hardness += LFO_UNIT_DEPTH * gesture.depth * DOWN;
			const double off = difference(*moved, *turned, module), still = difference(*duo(), *turned, module);
			std::printf("    error %.3g, and %.3g when nothing moves them\n", off, still);
			bool ok = told(off < GOLDEN_TOLERANCE && still > 0.05, module == 0 ? "one gesture, two knobs of its module, one up and one down" : "the same on another module, while its own does not sound");
			if (module > 0)
			{
				moved->modules[0].geom = GEOM_OFF;
				NetworkSolver::planGestures(*moved);
				ok &= told(difference(*moved, *duo(), module) < GOLDEN_TOLERANCE, "off, it lets the other module go");
			}
			return ok;
		}

		// The parameters say the same, and a sound that knew one knob a gesture keeps it, whole and in its module.
		bool parameters()
		{
			auto settings = ParameterRegistry::defaults();
			settings.values["m2_3_lfo_target"] = static_cast<float>(LfoTilt);
			settings.values["m2_3_lfo_depth"] = 0.5f;
			settings.values["m2_3_lfo_target2"] = static_cast<float>(LfoSize);
			settings.values["m2_3_lfo_to2"] = static_cast<float>(gestures::choiceOf(0, 1));
			settings.values["m2_3_lfo_amount2"] = -0.25f;
			auto model = std::make_unique<Model>();
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return told(false, "solved");
			const auto &plan = model->gestures;
			const int gesture = GesturePlan::indexOf(1, 2);
			const auto &own = plan.knobs[1][0], &other = plan.knobs[0][0];
			return told(plan.count == 1 && plan.moved[1] == 1 && own.target == LfoTilt && own.source.gesture == gesture && own.source.amount == 1.0 &&
				plan.moved[0] == 1 && other.target == LfoSize && other.source.gesture == gesture && other.source.amount == -0.25, "its parameters, and the ones it always had");
		}
	}

	bool GestureRoutesTest::run()
	{
		bool ok = cascade();
		ok &= matchesHand(0);
		ok &= matchesHand(1);
		ok &= parameters();
		return ok;
	}
}
