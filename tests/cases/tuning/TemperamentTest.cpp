// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/tuning/TemperamentTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/engine/KeyboardVoices.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/FreeWireSolver.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/Tuning.h"
#include "support/measure/PitchDetector.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool TemperamentTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};
		constexpr int KEY = 64; // E: a neutral third above C, two and a half commas flat
		constexpr double FLAT = -2.5, CENTS_PER_COMMA = 1200.0 / 53.0;
		auto model = std::make_unique<Model>();
		auto voices = std::make_unique<KeyboardVoices>();
		const auto solve = [&](int geom, int exciter, int set, double commas)
		{
			auto settings = ParameterRegistry::defaults();
			settings.values.at("m1_geom") = static_cast<float>(geom);
			settings.values.at("m1_exciter") = static_cast<float>(exciter);
			settings.values.at("m1_string_set") = static_cast<float>(set);
			settings.values.at("m1_" + temperament::degreeId(Tuning::pitchClass(KEY))) = static_cast<float>(commas);
			settings.values.at("m2_geom") = GEOM_OFF;
			return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
		};
		const auto cents = [](double hz, int key) { return 1200.0 * std::log2(hz / Tuning::noteFrequency(key)); };
		const auto pitch = [&](ModularVoice &voice)
		{
			std::vector<double> out(static_cast<std::size_t>(0.35 * DEFAULT_SAMPLE_RATE));
			for (auto &sample : out)
			{
				voice.tick(*model);
				sample = voice.getModuleOutput(0);
			}
			out.erase(out.begin(), out.begin() + static_cast<std::ptrdiff_t>(0.1 * DEFAULT_SAMPLE_RATE));
			return PitchDetector::detect(out, DEFAULT_SAMPLE_RATE, Tuning::noteFrequency(KEY));
		};
		const auto start = [&](int key) -> ModularVoice &
		{
			voices->reset();
			return (*voices)[voices->attack(*model, key, 0.7, DEFAULT_SAMPLE_RATE)];
		};

		struct Played
		{
			const char *name;
			int geom, exciter, set;
			double tolerance; // cents
		};
		constexpr Played CASES[] = {{"guitar", GEOM_STRING, ExciterPluck, ClassicalGuitar, 1.0},
									{"sitar", GEOM_STRING, ExciterPluck, Sitar, 1.0},
									{"sarod", GEOM_STRING, ExciterPluck, Sarod, 1.0},
									{"open tube", GEOM_OPEN_TUBE, ExciterBlow, GenericStrings, 5.0}}; // a jet pulls its pipe a little
		for (const auto &p : CASES)
		{
			if (!solve(p.geom, p.exciter, p.set, 0.0))
				return check(false, p.name), false;
			const double equal = pitch(start(KEY));
			solve(p.geom, p.exciter, p.set, FLAT);
			const double moved = 1200.0 * std::log2(pitch(start(KEY)) / equal);
			std::printf("  %-10s %+.1f cents\n", p.name, moved);
			check(std::abs(moved - FLAT * CENTS_PER_COMMA) < p.tolerance, "the key sounds its commas");
		}

		auto &low = start(KEY - OCTAVE_SEMITONES);
		low.tick(*model);
		check(std::abs(cents(low.body(0).playedFrequency(), KEY - OCTAVE_SEMITONES) - FLAT * CENTS_PER_COMMA) < 1e-6, "in every octave");
		auto &other = start(KEY + 1);
		other.tick(*model);
		check(other.body(0).playedFrequency() == Tuning::noteFrequency(KEY + 1), "the other notes stay exactly in place");

		// A held note follows the knob and comes back without drifting.
		auto &held = start(KEY);
		for (const double commas : {4.0, -1.5, 0.0})
		{
			solve(GEOM_OPEN_TUBE, ExciterBlow, GenericStrings, commas);
			held.updateLiveParams(*model, DEFAULT_SAMPLE_RATE);
			held.tick(*model);
			check(std::abs(cents(held.body(0).playedFrequency(), KEY) - commas * CENTS_PER_COMMA) < 1e-6, "a held note follows its knob");
		}

		// The sequencer writes keys too.
		solve(GEOM_OPEN_TUBE, ExciterBlow, GenericStrings, FLAT);
		auto sequencer = std::make_unique<ModularVoice>();
		sequencer->arm(*model, DEFAULT_SAMPLE_RATE);
		sequencer->triggerModule(0, KEY, 0.7, *model, DEFAULT_SAMPLE_RATE);
		sequencer->tick(*model);
		check(std::abs(cents(sequencer->body(0).playedFrequency(), KEY) - FLAT * CENTS_PER_COMMA) < 1e-6, "the sequencer plays the same scale");

		// Turning a peg by hand must agree with the network solving the wire at its new pitch.
		const auto direct = FreeWireSolver::solve(courses::openScale(Sitar), KEY + 1, tarab::GAUGE_MM, KEY);
		const auto turned = FreeWireSolver::solve(courses::openScale(Sitar), KEY, tarab::GAUGE_MM, KEY).tuned(std::exp2(1.0 / SEMITONES_PER_OCTAVE));
		const auto same = [](double a, double b) { return std::abs(a / b - 1.0) < 1e-4; };
		check(same(turned.hz, direct.hz) && same(turned.length, direct.length) && same(turned.tension, direct.tension) &&
				  same(turned.dispersion, direct.dispersion) && same(turned.port, direct.port) && same(turned.mass, direct.mass),
			  "a retuned sympathetic string is the one the network finds");

		// Every sympathetic string rings with the key of its own name.
		auto settings = ParameterRegistry::defaults();
		settings.values.at("m1_geom") = GEOM_STRING;
		settings.values.at("m1_exciter") = ExciterPluck;
		settings.values.at("m1_string_set") = Sitar;
		settings.values.at("m1_" + std::string(tarab::ENABLE_ID)) = 1.0f;
		for (int i = 0; i < OCTAVE_SEMITONES; ++i)
			settings.values.at("m1_" + temperament::degreeId(i)) = static_cast<float>(i % 3 - 1);
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return check(false, "sitar in commas"), false;
		int wires = 0;
		bool together = true;
		const auto &plan = model->noteMaps[0].tarab;
		for (int i = 0; i < tarab::CAPACITY; ++i)
			if (plan.wires[i])
			{
				const int key = static_cast<int>(std::lround(Tuning::noteOf(plan.wires[i]->hz)));
				together &= std::abs(plan.wires[i]->hz * plan.tune[i] / model->temperaments[0].frequency(key) - 1.0) < 1e-9;
				++wires;
			}
		check(wires > 0 && together, "the sympathetic strings follow the scale");

		// Two modules, two scales, one key: the first counts its third degree from C, the second from D.
		auto pair = ParameterRegistry::defaults();
		for (const char *module : {"m1_", "m2_"})
		{
			pair.values.at(module + std::string("geom")) = GEOM_OPEN_TUBE;
			pair.values.at(module + std::string("exciter")) = ExciterBlow;
		}
		pair.values.at("m1_" + temperament::degreeId(4)) = static_cast<float>(FLAT);
		pair.values.at("m2_" + temperament::degreeId(2)) = 1.0f;
		pair.values.at("m2_" + std::string(temperament::TONIC_ID)) = 2.0f;
		if (!NetworkSolver::solve(pair, DEFAULT_SAMPLE_RATE, *model))
			return check(false, "two scales"), false;
		auto &both = start(KEY);
		both.tick(*model);
		check(std::abs(cents(both.body(0).playedFrequency(), KEY) - FLAT * CENTS_PER_COMMA) < 1e-6 &&
				  std::abs(cents(both.body(1).playedFrequency(), KEY) - CENTS_PER_COMMA) < 1e-6,
			  "each module plays its own scale, from its own tonic");
		return ok;
	}
}
