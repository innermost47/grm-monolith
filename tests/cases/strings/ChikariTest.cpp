// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/ChikariTest.h"
#include "core/strings/sympathetic/SitarKeys.hpp"
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/strings/sympathetic/ChikariSolver.h"
#include "core/engine/Engine.h"
#include "core/strings/MeendConstants.hpp"
#include "support/measure/AllocationTracker.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/tuning/Tuning.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool ChikariTest::run()
	{
		using namespace instrument;
		auto settings = ParameterRegistry::defaults();
		settings.values.at("m1_string_set") = Sitar;
		settings.values.at("m1_exciter") = ExciterPluck;
		auto model = std::make_unique<Model>();
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;
		auto &map = model->noteMaps[0];
		const auto baseline = map.chikari.wires;
		const int notes[]{57, 62, 74};
		for (int i = 0; i < chikari::COUNT; ++i)
		{
			if (!baseline[i])
				return false;
			const auto &w = *baseline[i];
			const double frequency = std::sqrt(w.tension / (w.mass * w.length)) / 2.0;
			std::printf("  wire %d: %.2f Hz, %.2f mm, %.2f N\n", i + 5, w.hz, w.length * 1000, w.tension);
			if (std::abs(w.hz - Tuning::noteFrequency(notes[i])) > GOLDEN_TOLERANCE ||
				std::abs(frequency / w.hz - 1.0) > GOLDEN_TOLERANCE || w.port <= 0 || w.dispersion <= 0)
				return false;
		}
		if (std::abs(baseline[0]->length - courses::SITAR_LENGTH) > GOLDEN_TOLERANCE ||
			std::abs(baseline[1]->length / baseline[2]->length - 2.0) > GOLDEN_TOLERANCE || map.tarab.count)
			return false;
		settings.values.at("m1_tarab_enabled") = 1.0f;
		settings.values.at("m1_tarab_tonic") = 61;
		settings.values.at("m1_tarab_raga") = 4; // Malkauns omits Pa.
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !map.tarab.count || map.chikari.wires[0])
			return false;
		for (int i : {1, 2})
		{
			const auto &w = map.chikari.wires[i];
			if (!w || std::abs(w->length - baseline[i]->length) > GOLDEN_TOLERANCE ||
				std::abs(w->hz - Tuning::noteFrequency(notes[i] - 1)) > GOLDEN_TOLERANCE)
				return false;
		}
		map.stringSet = ClassicalGuitar;
		ChikariSolver::apply(map, 0, tarab::DEFAULT_SA);
		for (const auto &wire : map.chikari.wires)
			if (wire)
				return false;
		settings.values.at("m1_chikari_enabled") = 1.0f;
		settings.values.at("m1_tarab_raga") = 0;
		settings.values.at("m2_geom") = GEOM_OFF;
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) || !map.chikari.handles(chikari::SWEEP))
			return false;
		auto voices = std::make_unique<KeyboardVoices>();
		voices->attack(*model, chikari::SWEEP, 0.9, DEFAULT_SAMPLE_RATE);
		if (voices->size() != 0)
			return false;
		auto engine = std::make_unique<Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		juce::AudioBuffer<float> block(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
		std::array<float, 4096> samples{};
		AllocationTracker::begin();
		bool ok = engine->updateModel(*model);
		auto play = [&](int key, float velocity, int wheel, bool record)
		{
			engine->reset();
			engine->setPitchWheel(wheel);
			engine->noteOn(key, velocity);
			double energy = 0.0, difference = 0.0;
			for (int n = 0; n < static_cast<int>(samples.size()); n += RENDER_BLOCK_SIZE)
			{
				engine->render(block);
				engine->noteOff(key);
				for (int j = 0; j < RENDER_BLOCK_SIZE && n + j < static_cast<int>(samples.size()); ++j)
				{
					const float x = block.getSample(0, j);
					if (record)
						samples[n + j] = x;
					difference += std::abs(x - samples[n + j]);
					energy += x * x;
				}
			}
			ok &= std::isfinite(energy) && energy > 0;
			return difference;
		};
		play(chikari::SWEEP, 1.0f, meend::WHEEL_CENTRE, true);
		ok &= play(chikari::SWEEP, 1.0f, meend::WHEEL_TOP, false) == 0.0;
		ok &= play(chikari::REVERSE, 1.0f, meend::WHEEL_CENTRE, false) > 0.0;
		for (int key : chikari::KEYS)
			play(key, 0.25f, meend::WHEEL_CENTRE, true);
		ok &= play(chikari::SWEEP, 0.25f, meend::WHEEL_CENTRE, false) == 0.0;
		ok &= AllocationTracker::end() == 0;
		settings.values.at("m1_tarab_enabled") = 1;
		settings.values.at("m1_tarab_play") = 1;
		settings.values.at("m1_tarab_sweep") = 1;
		for (int i = 0; i < sitar::COUNT; ++i)
			settings.values.at("m1_" + sitar::id(i)) = static_cast<float>(MIDI_NOTE_MAX - i);
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;
		for (int i = 0; i < sitar::COUNT; ++i)
			ok &= map.gesture(MIDI_NOTE_MAX - i) == sitar::defaultKey(i) && !map.openKey(sitar::defaultKey(i));
		AllocationTracker::begin();
		engine->updateModel(*model);
		ok &= play(MIDI_NOTE_MAX, 0.25f, meend::WHEEL_CENTRE, false) == 0.0;
		play(MIDI_NOTE_MAX - 5, 1.0f, meend::WHEEL_CENTRE, true);
		play(MIDI_NOTE_MAX - sitar::ROW, 1.0f, meend::WHEEL_CENTRE, true);
		ok &= AllocationTracker::end() == 0;
		// Moving every gesture above the melody must leave the entire lower zone silent.
		const int open = courses::SITAR_KEYS[courses::SITAR_COUNT - 1];
		voices->reset();
		for (int key = MIDI_NOTE_MIN; key < open; ++key)
		{
			voices->attack(*model, key, 1.0, DEFAULT_SAMPLE_RATE);
			ok &= voices->size() == 0;
		}
		voices->attack(*model, open, 1.0, DEFAULT_SAMPLE_RATE);
		ok &= voices->size() == 1;
		for (int key : {MIDI_NOTE_MAX - 5, MIDI_NOTE_MAX - 6, MIDI_NOTE_MAX - sitar::ROW})
		{
			for (bool hard : {false, true})
			{
				settings.values.at("m1_force") = static_cast<float>(hard ? PARAM_FORCE_MAX : PARAM_FORCE_MIN);
				settings.values.at("m1_hardness") = hard ? 1.0f : 0.0f;
				if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
					return false;
				engine->updateModel(*model);
				ok &= play(key, 1.0f, meend::WHEEL_CENTRE, !hard) == 0.0;
			}
		}
		for (int mode = 0; mode < 8; ++mode)
		{
			settings.values.at("m1_chikari_enabled") = static_cast<float>(mode & 1);
			settings.values.at("m1_tarab_play") = static_cast<float>((mode >> 1) & 1);
			settings.values.at("m1_tarab_sweep") = static_cast<float>(mode >> 2);
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			ok &= map.melodyKey(open - 1) == (mode == 0) && map.melodyKey(open);
		}
		settings.values.at("m2_geom") = GEOM_STRING;
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;
		voices->reset();
		const int bass = voices->attack(*model, open - 1, 1.0, DEFAULT_SAMPLE_RATE);
		ok &= bass >= 0 && !(*voices)[bass].holdsModule(0) && (*voices)[bass].holdsModule(1);
		settings.values.at("m1_" + sitar::id(1)) = MIDI_NOTE_MAX;
		settings.values.at("m1_" + sitar::id(2)) = MIDI_NOTE_MIN;
		return ok && NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) &&
			map.gesture(MIDI_NOTE_MAX) == chikari::SWEEP && map.gesture(MIDI_NOTE_MIN) == chikari::KEYS[0];
	}
}
