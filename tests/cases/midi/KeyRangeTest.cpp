// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/midi/KeyRangeTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/engine/KeyboardVoices.h"
#include "core/engine/Engine.h"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "core/midi/TouchConstants.hpp"
#include "core/tuning/Tuning.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	bool KeyRangeTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};
		constexpr int SPLIT = 60, OCTAVE_UP = 1;
		auto settings = ParameterRegistry::defaults();
		const auto set = [&](int module, const char *suffix, double value) { settings.values.at(ParameterRegistry::modulePrefix(module) + suffix) = static_cast<float>(value); };
		set(0, "geom", GEOM_STRING);
		set(1, "geom", GEOM_BAR);
		set(0, keyrange::HIGH_ID, SPLIT - 1);
		set(1, keyrange::LOW_ID, SPLIT);
		set(1, keyrange::OCTAVE_ID, keyrange::OCTAVES + OCTAVE_UP);
		set(0, "voicing", static_cast<double>(Voicing::MonoLegato));
		auto model = std::make_unique<Model>();
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;

		auto voices = std::make_unique<KeyboardVoices>();
		const auto heard = [&](ModularVoice &voice)
		{
			unsigned modules = 0;
			for (int i = 0; i < static_cast<int>(0.05 * DEFAULT_SAMPLE_RATE); ++i)
			{
				voice.tick(*model);
				for (int m = 0; m < 2; ++m)
					modules |= std::abs(voice.getModuleOutput(m)) > 0.0 ? 1u << m : 0u;
			}
			return modules;
		};
		const int left = voices->attack(*model, SPLIT - 1, 0.8, DEFAULT_SAMPLE_RATE);
		check(left >= 0 && heard((*voices)[left]) == 1u, "the last key of the first range plays only the first module");
		const int right = voices->attack(*model, SPLIT, 0.8, DEFAULT_SAMPLE_RATE);
		check(right >= 0 && right != left && heard((*voices)[right]) == 2u, "the next key plays only the second, without a legato across the split");
		if (right < 0)
			return false;
		check(std::abs((*voices)[right].getModuleFrequency(1) / Tuning::noteFrequency(SPLIT + OCTAVE_UP * OCTAVE_SEMITONES) - 1.0) < 1e-9, "one octave up from its key");

		auto sequenced = std::make_unique<ModularVoice>();
		sequenced->arm(*model, DEFAULT_SAMPLE_RATE);
		sequenced->triggerModule(1, SPLIT - 12, 0.8, *model, DEFAULT_SAMPLE_RATE);
		check(std::abs(sequenced->getModuleFrequency(1) / Tuning::noteFrequency(SPLIT - 12) - 1.0) < 1e-9, "the sequencer keeps its own notes");

		set(1, keyrange::OCTAVE_ID, keyrange::OCTAVES);
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;
		voices->reset();
		const int plain = voices->attack(*model, SPLIT, 0.8, DEFAULT_SAMPLE_RATE);
		check(plain >= 0 && std::abs((*voices)[plain].getModuleFrequency(1) / Tuning::noteFrequency(SPLIT) - 1.0) < 1e-9, "and as played without a shift");

		// The drone keys of a sitar leave the left hand to another module.
		set(0, "exciter", ExciterPluck);
		set(0, "string_set", Sitar);
		set(0, "chikari_enabled", 1);
		set(0, keyrange::LOW_ID, 0);
		set(0, keyrange::HIGH_ID, 127);
		auto engine = std::make_unique<Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		juce::AudioBuffer<float> block(RENDER_CHANNELS, RENDER_BLOCK_SIZE);
		const auto strikes = [&](int low)
		{
			set(0, keyrange::LOW_ID, static_cast<float>(low));
			if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
				return false;
			engine->reset();
			engine->updateModel(*model);
			engine->noteOn(36, 0.8f, 1u);
			engine->render(block);
			return block.getMagnitude(0, RENDER_BLOCK_SIZE) > 0.0f;
		};
		const bool gestures = strikes(0) && !strikes(SPLIT);
		check(gestures, "the drone keys of a sitar stay inside its range");

		// What the window plays sounds all the same: out of the range, without the keyboard, and at once.
		set(1, "keyboard", 0);
		set(1, touch::TRIGGER_ID, 1);
		if (!NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model))
			return false;
		constexpr int ASIDE = SPLIT - 5;
		voices->reset();
		const auto peak = [&](int slot)
		{
			double most = 0.0;
			for (int i = 0; slot >= 0 && i < static_cast<int>(0.05 * DEFAULT_SAMPLE_RATE); ++i)
			{
				(*voices)[slot].tick(*model);
				most = std::max(most, std::abs((*voices)[slot].getModuleOutput(1)));
			}
			return most;
		};
		check(peak(voices->attack(*model, ASIDE, 0.8, DEFAULT_SAMPLE_RATE, 2u)) == 0.0, "a key it is not given to leaves it silent");
		const int asked = voices->attack(*model, ASIDE, 0.8, DEFAULT_SAMPLE_RATE, 2u, KeyboardVoices::Stroke::Asked);
		check(peak(asked) > 0.0, "the window makes it sound");
		voices->update(*model, DEFAULT_SAMPLE_RATE);
		check(asked >= 0 && (*voices)[asked].keyHeld(1), "and holds it");
		voices->releaseKey(*model, ASIDE, {}, 2u);
		check(asked >= 0 && !(*voices)[asked].keyHeld(1), "until it lets go");
		return ok;
	}
}
