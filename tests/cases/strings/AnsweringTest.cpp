// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/strings/AnsweringTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/Engine.h"
#include "core/modules/ModulePower.hpp"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	using namespace instrument;

	namespace
	{
		constexpr int NOTES[] = {48, 52, 55, 60, 64, 67};

		// The same instrument four times, tied to each other as much as `tied`. Keys play those of `played`, one bit each.
		class Ensemble
		{
		public:
			Ensemble(const std::string &preset, float tied, unsigned played) : model(std::make_unique<Model>()), engine(std::make_unique<Engine>())
			{
				settings = ParameterRegistry::defaults();
				for (const auto &[id, value] : PresetSound::load(preset))
					if (id.rfind("m1_", 0) == 0)
						for (int m = 0; m < NUM_MODULES; ++m)
							set(ParameterRegistry::modulePrefix(m) + id.substr(3), value);
				for (int m = 0; m < NUM_MODULES; ++m)
					set(ParameterRegistry::modulePrefix(m) + "keyboard", (played >> m & 1u) != 0 ? 1.0f : 0.0f);
				tie(tied);
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				solve();
			}

			void set(const std::string &id, float value)
			{
				if (settings.values.count(id) != 0)
					settings.values[id] = value;
			}
			void tie(float strength)
			{
				for (int a = 0; a < NUM_MODULES; ++a)
					for (int b = a + 1; b < NUM_MODULES; ++b)
						set(ParameterRegistry::couplingId(a, b), strength);
			}
			void solve() { ready = NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model) && engine->updateModel(*model); }

			// The loudest sample of that time, infinite when it ran away.
			double listen(double seconds)
			{
				double loudest = 0.0;
				for (int left = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE); left > 0; --left)
				{
					engine->render(buffer);
					for (int c = 0; c < buffer.getNumChannels(); ++c)
						for (int n = 0; n < buffer.getNumSamples(); ++n)
						{
							const double x = std::abs(buffer.getSample(c, n));
							loudest = std::isfinite(x) ? std::max(loudest, x) : INFINITY;
						}
				}
				return loudest;
			}
			int work() const { return engine->ringingWork(); }

			Settings settings;
			std::unique_ptr<Model> model;
			std::unique_ptr<Engine> engine;
			juce::AudioBuffer<float> buffer{RENDER_CHANNELS, RENDER_BLOCK_SIZE};
			bool ready = false;
		};

		bool check(bool condition, const char *what)
		{
			std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
			return condition;
		}
	}

	bool AnsweringTest::run()
	{
		juce::ScopedNoDenormals noDenormals;
		bool ok = true;

		for (const char *preset : {"Guzheng", "Piano", "Children Choir", "Manjira"})
		{
			int added[2]{}, asked[2]{}; // by the instruments that answer, for one note then for six
			for (const int many : {0, 1})
			{
				Ensemble alone(preset, 0.0f, 1u), tied(preset, 0.5f, 1u);
				for (auto *each : {&alone, &tied})
				{
					ok &= each->ready;
					for (std::size_t i = 0; i < (many ? std::size(NOTES) : 1); ++i)
						each->engine->noteOn(NOTES[i], 0.7f);
					each->listen(0.1);
				}
				asked[many] = alone.work();
				added[many] = tied.work() - alone.work();
			}
			std::printf("    %s: one note asks %d, and %d for three instruments that answer; six ask %d, and %d\n", preset, asked[0], added[0], asked[1], added[1]);
			ok &= check(added[0] > 0 && added[1] <= added[0] * 5 / 4, "an instrument that answers is there once, whatever the notes");
		}
		{
			Ensemble tied("Sitar", 0.5f, 1u);
			tied.set("m1_gain", -60.0f);
			tied.solve();
			tied.listen(0.1);
			const double before = tied.listen(0.1);
			for (const int note : NOTES)
				tied.engine->noteOn(note, 0.8f);
			const double answered = tied.listen(1.0);
			for (const int note : NOTES)
				tied.engine->noteOff(note);
			tied.tie(0.0f);
			tied.solve();
			tied.listen(20.0);
			const double after = tied.listen(0.2);
			std::printf("    the others alone: %.1f dB, once they are untied: %.1f dB\n", 20.0 * std::log10(answered + 1e-12), 20.0 * std::log10(after + 1e-12));
			ok &= check(before < 1e-6 && answered > 1e-4, "the instruments nobody plays are heard");
			ok &= check(after < answered * 0.01, "they die away once they are untied");
		}
		int away = 0;
		for (const char *preset : {"Sitar", "Piano", "Tabla", "Bansuri", "Man Singer", "Manjira", "Guzheng", "Didgeridoo"})
		{
			Ensemble tied(preset, 1.0f, 1u);
			for (int key = 36; key < 84; key += 2)
				tied.engine->noteOn(key, 1.0f);
			const double early = tied.listen(0.7);
			for (int key = 36; key < 84; key += 2)
				tied.engine->noteOff(key);
			tied.listen(1.0);
			const double late = tied.listen(0.5);
			if (!(early < 4.0) || !(late <= early))
			{
				++away;
				std::printf("    %s runs away: %.3g, then %.3g\n", preset, early, late);
			}
		}
		ok &= check(away == 0, "twenty-four notes at full sympathy never run away");
		return ok;
	}
}
