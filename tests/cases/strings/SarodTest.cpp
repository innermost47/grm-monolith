// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/SarodTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/strings/sympathetic/ChikariSolver.h"
#include "core/engine/KeyboardVoices.h"
#include "core/bodies/NetworkSolver.h"
#include "core/bodies/NoteScaling.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/sympathetic/TarabSolver.h"
#include "core/tuning/Tuning.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool SarodTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};
		constexpr int FROM = 60, TO = 64; // both on the Sa string
		auto settings = ParameterRegistry::defaults();
		settings.values.at("m1_string_set") = Sarod;
		settings.values.at("m1_exciter") = ExciterPluck;
		settings.values.at("m1_voicing") = static_cast<float>(Voicing::WireLegato);
		settings.values.at("m1_chikari_enabled") = 1.0f;
		settings.values.at("m2_geom") = GEOM_OFF;
		auto model = std::make_unique<Model>();
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;
		const auto &map = model->noteMaps[0];

		bool playable = true;
		for (int i = 0; i < courses::SAROD_COUNT; ++i)
		{
			const double hz = Tuning::noteFrequency(courses::SAROD_KEYS[i]);
			const double tension = NoteScaling::apply(model->modules[0], map, hz).tension;
			std::printf("  string %d: %5.1f Hz, %2.0f N\n", courses::SAROD_COUNT - i, hz, tension);
			playable &= tension > 25.0 && tension < 70.0;
		}
		check(playable, "the published gauges reach their notes under a light, even tension");
		check(map.chikari.enabled && map.chikari.handles(chikari::SWEEP), "the sarod has its drone strings");

		// Its open strings are as long as the others, and the keys below its melody are theirs, as on a sitar.
		check(std::abs(ChikariSolver::length(Sarod, 0) / courses::SAROD_LENGTH - ChikariSolver::length(Sitar, 0) / courses::SITAR_LENGTH) < 1e-6 &&
				  TarabSolver::wire(Sarod, FROM).tension > TarabSolver::wire(Sitar, FROM).tension,
			  "its rhythm strings and its sympathetic ones have its own length");
		const auto lowest = [&settings](bool plucked)
		{
			settings.values.at("m1_tarab_enabled") = 1.0f;
			settings.values.at("m1_tarab_play") = plucked ? 1.0f : 0.0f;
			auto kept = std::make_unique<Model>();
			int key = 0;
			if (NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *kept))
				while (key < 127 && !kept->noteMaps[0].melodyKey(key))
					++key;
			return key;
		};
		const int above = lowest(false), higher = lowest(true);
		std::printf("  the melody starts at %d, at %d once the sympathetic strings are plucked too\n", above, higher);
		check(above == courses::SAROD_KEYS[0] && higher == courses::SAROD_KEYS[1], "the low keys are kept for the open strings");
		settings.values.at("m1_tarab_enabled") = settings.values.at("m1_tarab_play") = 0.0f;

		const auto open = NoteScaling::apply(model->modules[0], map, Tuning::noteFrequency(FROM));
		const auto stopped = NoteScaling::apply(model->modules[0], map, Tuning::noteFrequency(TO));
		check(std::abs(open.tension / stopped.tension - 1.0) < 0.01 && stopped.size < open.size, "a higher note shortens the same string");

		auto voices = std::make_unique<KeyboardVoices>();
		const int slot = voices->attack(*model, FROM, 0.8, DEFAULT_SAMPLE_RATE);
		if (slot < 0)
			return false;
		auto &voice = (*voices)[slot];
		const auto run = [&](double seconds, double &widest)
		{
			double last = voice.getModuleFrequency(0);
			for (int i = 0; i < static_cast<int>(seconds * DEFAULT_SAMPLE_RATE); ++i)
			{
				voice.tick(*model);
				const double now = voice.getModuleFrequency(0);
				widest = std::max(widest, SEMITONES_PER_OCTAVE * std::abs(std::log2(now / last)));
				last = now;
			}
		};
		double still = 0.0, widest = 0.0;
		run(0.2, still);
		check(voices->attack(*model, TO, 0.8, DEFAULT_SAMPLE_RATE) == -1 && voices->size() == 1, "an overlapping key slides instead of plucking");
		run(10.0 * SLIDE_TIME_CONSTANT_SECONDS, widest);
		std::printf("  widest step of the slide: %.2f st\n", widest);
		check(still < 1e-9 && widest > 0.0 && widest < 0.5, "the nail passes between the semitones, no fret stops it");
		check(std::abs(voice.getModuleFrequency(0) / Tuning::noteFrequency(TO) - 1.0) < 1e-3, "and lands on the note");

		// Whatever was asked, two notes of one string cannot sound together; two strings can.
		settings.values.at("m1_voicing") = static_cast<float>(Voicing::Poly);
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;
		voices->reset();
		voices->attack(*model, FROM, 0.8, DEFAULT_SAMPLE_RATE);
		voices->attack(*model, TO, 0.8, DEFAULT_SAMPLE_RATE);
		const int together = voices->size();
		voices->attack(*model, courses::SAROD_KEYS[1], 0.8, DEFAULT_SAMPLE_RATE);
		std::printf("  %d voice for two keys of one string, %d with another string\n", together, voices->size());
		check(together == 1 && voices->size() == 2, "a string sounds one note at a time, two strings sound together");
		return ok;
	}
}
