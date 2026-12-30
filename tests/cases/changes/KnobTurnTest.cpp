// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/changes/KnobTurnTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <future>
#include <memory>
#include <string>
#include <vector>
#include "core/engine/Engine.h"
#include "core/engine/ModularVoice.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr int BLOCK = 512, STILL = 14, TURNED = 26; // samples between two answers of the solver, and blocks before and during the turn
		constexpr double REACH = 0.25;						// of the travel of the knob, over the turn
		// The wave may not bend more where a setting arrives than it does around, unless nobody can hear it.
		constexpr double SMOOTH = 1.5, UNHEARD = 1e-3;
		constexpr double UNMOVED = -120.0; // dB
		constexpr int AT_ONCE = 8;		   // renders side by side

		struct Turn
		{
			std::string what;
			std::vector<double> wave;
		};

		const ParamDef &definition(const std::string &id)
		{
			const auto &all = ParameterRegistry::definitions();
			return *std::find_if(all.begin(), all.end(), [&id](const ParamDef &d) { return d.id == id; });
		}

		// A setting, then the same one `share` of the way through the turn.
		float turned(const ParamDef &d, float from, double share)
		{
			const double span = std::log(static_cast<double>(d.max) / std::max(d.min, 1e-9f));
			const double travel = d.logScale ? std::log(from / d.min) / span : (from - d.min) / (d.max - d.min);
			const double there = travel + (travel > 0.6 ? -REACH : REACH) * share;
			return static_cast<float>(d.logScale ? d.min * std::exp(there * span) : d.min + (d.max - d.min) * there);
		}

		std::vector<double> turn(Settings settings, const std::string &id, const std::function<void(const Model &)> &start,
								 const std::function<void(const Model &)> &update, const std::function<void(const Model &, std::vector<double> &)> &play)
		{
			const auto &d = definition(id);
			const float from = settings.values[id];
			auto model = std::make_unique<Model>();
			NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
			start(*model);
			std::vector<double> wave;
			for (int b = 0; b < STILL + TURNED; ++b)
			{
				if (b >= STILL)
				{
					settings.values[id] = turned(d, from, static_cast<double>(b - STILL + 1) / TURNED);
					NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
					update(*model);
				}
				play(*model, wave);
			}
			return wave;
		}

		// One body, one way of playing it.
		Turn turnBody(int geom, int exciter, const std::string &knob, bool keytracked)
		{
			auto settings = ParameterRegistry::defaults();
			for (int m = 1; m < NUM_MODULES; ++m)
				settings.values[ParameterRegistry::modulePrefix(m) + "geom"] = static_cast<float>(GEOM_OFF);
			settings.values["m1_geom"] = static_cast<float>(geom);
			settings.values["m1_exciter"] = static_cast<float>(exciter);
			settings.values["m1_keytrack"] = keytracked ? 1.0f : 0.0f;
			auto voice = std::make_unique<ModularVoice>();
			return {definition("m1_geom").choices[static_cast<std::size_t>(geom)] + " / " + definition("m1_exciter").choices[static_cast<std::size_t>(exciter)] + (keytracked ? ", on the keys, " : ", ") + knob,
					turn(std::move(settings), "m1_" + knob,
						 [&](const Model &m) { voice->start(m, 60, 0.8, DEFAULT_SAMPLE_RATE); },
						 [&](const Model &m) { voice->updateLiveParams(m, DEFAULT_SAMPLE_RATE); },
						 [&](const Model &m, std::vector<double> &wave)
						 {
							 for (int i = 0; i < BLOCK; ++i)
							 {
								 voice->tick(m);
								 wave.push_back(voice->getModuleOutput(0));
							 }
						 })};
		}

		// A whole instrument, with its soundboard, its free strings and its room.
		Turn turnPreset(const std::string &preset, const std::string &id)
		{
			auto settings = ParameterRegistry::defaults();
			for (const auto &[name, value] : PresetSound::load(preset))
				settings.values[name] = value;
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, BLOCK);
			juce::AudioBuffer<float> buffer(2, BLOCK);
			return {preset + ", " + id,
					turn(std::move(settings), id,
						 [&](const Model &m)
						 {
							 engine->updateModel(m);
							 for (const int note : {48, 55, 62})
								 engine->noteOn(note, 0.8f);
						 },
						 [&](const Model &m) { engine->updateModel(m); },
						 [&](const Model &, std::vector<double> &wave)
						 {
							 buffer.clear();
							 engine->render(buffer);
							 wave.insert(wave.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + BLOCK);
						 })};
		}

		// The same model again and again, as when a knob of another module turns: how far the sound goes from the one left alone, dB.
		double restless(const std::string &preset)
		{
			const auto play = [&preset](bool again)
			{
				auto settings = ParameterRegistry::defaults();
				for (const auto &[name, value] : PresetSound::load(preset))
					settings.values[name] = value;
				auto model = std::make_unique<Model>();
				NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
				auto engine = std::make_unique<Engine>();
				engine->prepare(DEFAULT_SAMPLE_RATE, BLOCK);
				engine->updateModel(*model);
				for (const int note : {48, 55, 62})
					engine->noteOn(note, 0.8f);
				juce::AudioBuffer<float> buffer(2, BLOCK);
				std::vector<float> wave;
				for (int b = 0; b < STILL + TURNED; ++b)
				{
					if (b >= STILL && again)
						engine->updateModel(*model);
					buffer.clear();
					engine->render(buffer);
					wave.insert(wave.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + BLOCK);
				}
				return wave;
			};
			const auto alone = play(false), again = play(true);
			double energy = 1e-30, apart = 0.0;
			for (std::size_t n = 0; n < alone.size(); ++n)
			{
				energy += static_cast<double>(alone[n]) * alone[n];
				apart += std::pow(static_cast<double>(again[n]) - alone[n], 2);
			}
			return 10.0 * std::log10(apart / energy + 1e-30);
		}

		// 90th percentile over the turn, 0 when nobody hears it.
		double jump(const std::vector<double> &x)
		{
			const auto bend = [&x](std::size_t from, std::size_t to)
			{
				double most = 0.0;
				for (auto n = from; n < to; ++n)
					most = std::max(most, std::abs(x[n + 1] - 2.0 * x[n] + x[n - 1]));
				return most;
			};
			double loudest = 1e-30;
			for (const double v : x)
				loudest = std::max(loudest, std::abs(v));
			std::vector<double> ratios;
			for (std::size_t b = STILL; b < STILL + TURNED; ++b)
			{
				const auto t = b * BLOCK;
				const double there = bend(t - 1, t + 3);
				ratios.push_back(there < UNHEARD * loudest ? 0.0 : there / std::max(bend(t - 240, t - 8), bend(t + 9, t + 240)));
			}
			std::sort(ratios.begin(), ratios.end());
			return ratios[ratios.size() * 9 / 10];
		}
	}

	bool KnobTurnTest::run()
	{
		std::vector<std::function<Turn()>> turns;
		for (int g = GEOM_STRING; g < GEOM_COUNT; ++g)
			for (int e = 0; e < EXCITER_TYPE_COUNT; ++e)
				turns.push_back([=] { return turnBody(g, e, "size", false); });
		for (const auto *knob : {"size", "thickness", "tension", "shape", "pos", "pickup", "loss", "force", "pan"})
			for (const int g : {GEOM_STRING, GEOM_MEMBRANE, GEOM_CLOSED_TUBE})
				turns.push_back([=] { return turnBody(g, g == GEOM_CLOSED_TUBE ? static_cast<int>(ExciterLips) : 0, knob, true); });
		for (const auto *preset : {"Sitar", "Electric Sitar", "Sarod", "Guzheng", "Piano", "Tabla", "Djembe", "Daf", "Didgeridoo", "Man Singer", "Bansuri", "Pan Flute", "Sleigh Bells"})
			turns.push_back([=] { return turnPreset(preset, "m1_size"); });
		for (const auto *id : {"m1_out_mix", "coup_level", "coup_room", "coup_furnish", "m1_body_width", "m1_body_thickness", "m1_body_arch", "m1_body_depth",
							   "m1_body_hole", "m1_body_seat", "m1_body_bridge", "m1_body_listen", "m1_pos", "m1_jawari_curve"})
			turns.push_back([=] { return turnPreset("Sitar", id); });

		bool passed = true;
		double worst = 0.0;
		for (std::size_t first = 0; first < turns.size(); first += AT_ONCE)
		{
			std::vector<std::future<Turn>> renders;
			for (auto t = first; t < std::min(first + AT_ONCE, turns.size()); ++t)
				renders.push_back(std::async(std::launch::async, turns[t]));
			for (auto &render : renders)
			{
				const auto heard = render.get();
				const double most = jump(heard.wave);
				worst = std::max(worst, most);
				if (most <= SMOOTH)
					continue;
				std::fprintf(stderr, "[KnobTurn] %s: the wave breaks where the setting arrives (%.1f times what it does around)\n", heard.what.c_str(), most);
				passed = false;
			}
		}
		const std::vector<std::string> presets{"Sitar", "Electric Sitar", "Sarod", "Guzheng", "Piano", "Tabla", "Djembe", "Daf", "Didgeridoo", "Man Singer", "Dizi", "Pan Flute", "Tambourine"};
		std::vector<std::future<double>> apart;
		for (const auto &preset : presets)
			apart.push_back(std::async(std::launch::async, restless, preset));
		for (std::size_t i = 0; i < presets.size(); ++i)
			if (const double level = apart[i].get(); level > UNMOVED)
			{
				std::fprintf(stderr, "[KnobTurn] %s: a model that brings nothing new changes the sound (%.0f dB)\n", presets[i].c_str(), level);
				passed = false;
			}
		std::printf("  %d knobs turned under a held note, worst bend at the arrival of a setting %.2f of what the wave does around\n", static_cast<int>(turns.size()), worst);
		return passed;
	}
}
