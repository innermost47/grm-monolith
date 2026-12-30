// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/PersistentStringsTest.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "support/measure/AllocationTracker.h"
#include "support/reference/PianoReference.hpp"
#include "support/reference/TestConstants.hpp"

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

		// Two plucked strings ring on a key when the patch turns to a hammer: one is left.
		bool changeLayout(const Model &plucked, const Model &strings)
		{
			const auto board = std::make_unique<KeyboardVoices>(); // too big for the stack
			auto &keys = *board;
			const int note = piano::CHECK_KEY;
			const int first = keys.attack(plucked, note, 1.0, DEFAULT_SAMPLE_RATE);
			if (first < 0)
				return false;
			keys[first].release();
			const int held = keys.attack(plucked, note, 1.0, DEFAULT_SAMPLE_RATE);
			if (held < 0 || held == first)
				return false;
			keys.update(strings, DEFAULT_SAMPLE_RATE);
			return !keys[first].sounds(1u) && keys[held].sounds(1u);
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
			const int ringing = engine->soundingNotes();
			ok &= ringing >= MAX_VOICES && engine->ringingWork() <= VOICE_WORK + BANK_MODE_CAPACITY * NUM_MODULES;
			if (model.roomKeys.enabled)
			{
				int shown = 0;
				for (int i = 0; i < VOICE_POOL_SIZE; ++i)
					shown += engine->shown().note(0, i) >= piano::FIRST_KEY;
				ok &= shown == ringing;
			}
			engine->noteOn(piano::CHECK_KEY, 1.0f);
			engine->setSustainPedal(false);
			engine->render(buffer);
			if (model.roomKeys.enabled)
			{
				int others = 0, checked = 0;
				for (int i = 0; i < VOICE_POOL_SIZE; ++i)
					(engine->shown().note(0, i) == piano::CHECK_KEY ? checked : others) += engine->shown().note(0, i) >= 0.0f;
				ok &= checked == 1 && others == 0;
			}
			engine->reset();
			engine->render(buffer);
			const auto allocations = AllocationTracker::end();
			const double duration = piano::WINDOW_BLOCKS * RENDER_BLOCK_SIZE / DEFAULT_SAMPLE_RATE;
			int modules = 0;
			for (const auto &module : model.modules)
				modules += module.geom != GEOM_OFF;
			std::printf("%d modules, %d of %d sustained keys ring (Room Key %s): %.3f x audio duration, %zu allocations, %zu bytes per slot\n",
						modules, ringing, keys, model.roomKeys.enabled ? "on" : "off", elapsed.count() / duration, allocations, sizeof(ModularVoice));
			return ok && allocations == 0 && buffer.getMagnitude(0, RENDER_BLOCK_SIZE) == 0.0f;
		}
	}

	bool PersistentStringsTest::run()
	{
		auto settings = ParameterRegistry::defaults();
		auto model = std::make_unique<Model>();
		auto solve = [&]() { return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model); };
		settings.values.at("m1_shape") = 1.0f;
		settings.values.at("m2_geom") = GEOM_OFF;
		const float hammer = std::exchange(settings.values.at("m1_exciter"), static_cast<float>(ExciterPluck));
		if (!solve() || model->strings != 0u)
			return false;
		const auto plucked = std::make_unique<Model>(*model);
		settings.values.at("m1_exciter") = hammer;
		settings.values.at(ROOM_KEY_ID) = 0.0f;
		if (!solve() || !changeLayout(*plucked, *model) || !keyboard(*model))
			return false;
		settings.values.at(ROOM_KEY_ID) = 1.0f;
		if (!solve() || model->strings != 1u || !continuity(*model, false) || !continuity(*model, true))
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
			if (!solve() || model->strings != KeyboardVoices::ALL_MODULES || !keyboard(*model))
				return false;
		}
		settings.values.at("m1_keytrack") = 0.0f;
		return solve() && (model->strings & 1u) == 0;
	}
}
