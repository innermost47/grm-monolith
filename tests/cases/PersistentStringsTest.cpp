// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/PersistentStringsTest.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/Engine.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "support/AllocationTracker.h"
#include "support/PianoReference.hpp"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		bool continuity(const Model &model, bool pedal)
		{
			const auto board = std::make_unique<KeyboardVoices>(); // too big for the stack
			auto &keys = *board;
			const int note = piano::CHECK_KEY;
			const int slot = keys.attack(model, note, 1.0, DEFAULT_SAMPLE_RATE);
			if (slot < 0)
				return false;
			auto &voice = keys[slot];
			const auto other = std::make_unique<ModularVoice>();
			auto &reference = *other;
			reference.start(model, note, 1.0, DEFAULT_SAMPLE_RATE);
			for (int i = 0; i < piano::WINDOW_BLOCKS * RENDER_BLOCK_SIZE; ++i)
			{
				voice.tick(model);
				reference.tick(model);
			}
			if (pedal)
				voice.sustainRelease();
			else
				voice.release();
			// A zero impulse is a probe of state continuity. No time passes under the damper.
			keys.attack(model, note, 0.0, DEFAULT_SAMPLE_RATE);
			if (keys.size() != 1 || !voice.isKeyDown() || voice.isSustainedByPedal())
				return false;
			double energy = 0.0;
			for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
			{
				const double expected = reference.tick(model).left;
				const double actual = voice.tick(model).left;
				if (std::abs(actual - expected) > GOLDEN_TOLERANCE)
					return false;
				energy += actual * actual;
			}
			keys.attack(model, note, 1.0, DEFAULT_SAMPLE_RATE);
			double change = 0.0;
			for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
				change += std::abs(voice.tick(model).left - reference.tick(model).left);
			return energy > 0.0 && change > GOLDEN_TOLERANCE && keys.size() == 1;
		}

		bool changeLayout(const Model &mixed, const Model &strings)
		{
			const auto board = std::make_unique<KeyboardVoices>(); // too big for the stack
			auto &keys = *board;
			const int note = piano::CHECK_KEY;
			const int first = keys.attack(mixed, note, 1.0, DEFAULT_SAMPLE_RATE);
			if (first < 0)
				return false;
			keys[first].release();
			const int held = keys.attack(mixed, note, 1.0, DEFAULT_SAMPLE_RATE);
			if (held < 0 || held == first)
				return false;
			keys.update(strings, DEFAULT_SAMPLE_RATE);
			if (!keys[first].isFading() || keys[held].isFading())
				return false;
			for (int n = MIDI_NOTE_MIN; n <= MIDI_NOTE_MAX; ++n)
				keys.attack(strings, n, 1.0, DEFAULT_SAMPLE_RATE);
			if (keys.size() != MIDI_KEY_COUNT + 1)
				return false;
			keys.update(mixed, DEFAULT_SAMPLE_RATE);
			int retained = 0;
			for (int index : keys)
				if (!keys[index].isFading())
					++retained;
			return retained == MAX_VOICES;
		}

		bool keyboard(const Model &model)
		{
			juce::ScopedNoDenormals noDenormals;
			auto engine = std::make_unique<Engine>();
			engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
			if (!engine->updateModel(model))
				return false;
			juce::AudioBuffer<float> buffer(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
			constexpr int keys = piano::LAST_KEY - piano::FIRST_KEY + 1;
			AllocationTracker::begin();
			engine->setSustainPedal(true);
			for (int note = piano::FIRST_KEY; note <= piano::LAST_KEY; ++note)
			{
				engine->noteOn(note, 0.5f);
				engine->noteOff(note);
			}
			engine->render(buffer);
			const auto start = std::chrono::steady_clock::now();
			for (int i = 0; i < piano::WINDOW_BLOCKS; ++i)
				engine->render(buffer);
			const std::chrono::duration<double> elapsed = std::chrono::steady_clock::now() - start;
			bool ok = buffer.getMagnitude(0, RENDER_BLOCK_SIZE) > 0;
			if (model.roomKeys.enabled)
				for (int i = 0; i < keys; ++i)
					ok &= std::abs(engine->roomNote(0, i) - (piano::FIRST_KEY + i)) < GOLDEN_TOLERANCE;
			engine->noteOn(piano::CHECK_KEY, 1.0f);
			engine->setSustainPedal(false);
			engine->render(buffer);
			if (model.roomKeys.enabled)
				for (int i = 0; i < VOICE_POOL_SIZE; ++i)
					ok &= engine->roomNote(0, i) == (i == piano::CHECK_KEY - piano::FIRST_KEY ? piano::CHECK_KEY : -1);
			engine->reset();
			engine->render(buffer);
			const auto allocations = AllocationTracker::end();
			const double duration = piano::WINDOW_BLOCKS * RENDER_BLOCK_SIZE / DEFAULT_SAMPLE_RATE;
			int modules = 0;
			for (const auto &module : model.modules)
				modules += module.geom != GEOM_OFF;
			std::printf("%d modules, %d sustained keys (Room Key %s): %.3f x audio duration, %zu allocations, %zu bytes per slot\n",
						modules, keys, model.roomKeys.enabled ? "on" : "off", elapsed.count() / duration, allocations, sizeof(ModularVoice));
			return ok && allocations == 0 && buffer.getMagnitude(0, RENDER_BLOCK_SIZE) == 0.0f;
		}
	}

	bool PersistentStringsTest::run()
	{
		auto settings = ParameterRegistry::defaults();
		auto model = std::make_unique<Model>();
		auto solve = [&]() { return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model); };
		if (!solve() || model->persistentStrings)
			return false;
		const auto mixed = std::make_unique<Model>(*model);
		settings.values.at("m1_shape") = 1.0f;
		settings.values.at("m2_geom") = GEOM_OFF;
		settings.values.at(ROOM_KEY_ID) = 0.0f;
		if (!solve() || !changeLayout(*mixed, *model) || !keyboard(*model))
			return false;
		settings.values.at(ROOM_KEY_ID) = 1.0f;
		if (!solve() || !model->persistentStrings || !continuity(*model, false) || !continuity(*model, true))
			return false;
		if (!keyboard(*model))
			return false;
		for (int i = 1; i < NUM_MODULES; ++i)
		{
			const auto prefix = ParameterRegistry::modulePrefix(i);
			settings.values.at(prefix + "geom") = GEOM_STRING;
			settings.values.at(prefix + "shape") = 1.0f;
			settings.values.at(prefix + "out_mix") = settings.values.at("m1_out_mix");
		}
		for (float room : {0.0f, 1.0f})
		{
			settings.values.at(ROOM_KEY_ID) = room;
			if (!solve() || !model->persistentStrings || !keyboard(*model))
				return false;
		}
		settings.values.at("m1_keytrack") = 0.0f;
		return solve() && !model->persistentStrings;
	}
}
