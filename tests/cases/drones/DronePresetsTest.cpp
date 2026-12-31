// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/drones/DronePresetsTest.h"
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/bodies/NetworkSolver.h"
#include "core/drones/DroneConstants.hpp"
#include "core/drones/DroneSolver.h"
#include "core/engine/Engine.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"
#include "support/measure/PitchDetector.h"
#include "support/reference/TestConstants.hpp"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		using Sound = std::vector<double>;
		constexpr double OUT_OF_TUNE = 30.0; // cents: what a player's lips put right without thinking
		constexpr double SAME = 0.97;		 // of a sound with itself: it repeats
		constexpr double HEARD = 1e-4;

		struct Instrument
		{
			const char *name;
			int from, to; // the keys of its melody
		};
		constexpr Instrument INSTRUMENTS[] = {{"Duduk", 53, 71}, {"Cave Duduk", 41, 55}, {"Highland Bagpipe", 67, 81}, {"Uilleann Pipes", 62, 86}, {"Launeddas", 60, 76}, {"Shehnai and Sur", 60, 79}};

		class Stage
		{
		public:
			Stage(const char *preset, int silent)
			{
				for (const auto &[id, value] : PresetSound::load(preset))
					settings.values[id] = value;
				settings.values[ParameterRegistry::modulePrefix(silent) + "geom"] = GEOM_OFF;
				NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
				engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
				engine->updateModel(*model);
			}
			DronePlay drones(int module) const { return DroneSolver::read(settings, ParameterRegistry::modulePrefix(module)); }
			Sound hear(double seconds)
			{
				Sound heard;
				for (int n = 0; n < static_cast<int>(seconds * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE) + 1; ++n)
				{
					block.clear();
					engine->render(block);
					for (int i = 0; i < RENDER_BLOCK_SIZE; ++i)
						heard.push_back(0.5 * (block.getSample(0, i) + block.getSample(1, i)));
				}
				return heard;
			}
			Sound held(int key, double velocity)
			{
				engine->noteOn(key, static_cast<float>(velocity));
				hear(0.8);
				return hear(0.3);
			}

		private:
			Settings settings = ParameterRegistry::defaults();
			std::unique_ptr<Model> model = std::make_unique<Model>();
			std::unique_ptr<Engine> engine = std::make_unique<Engine>();
			juce::AudioBuffer<float> block{RENDER_CHANNELS, RENDER_BLOCK_SIZE};
		};

		// How much a sound is itself again after so many seconds.
		double again(const Sound &x, double after)
		{
			const double shift = after * DEFAULT_SAMPLE_RATE, part = shift - std::floor(shift);
			const auto whole = static_cast<std::size_t>(shift);
			double both = 0.0, one = 0.0, other = 0.0;
			for (std::size_t i = 0; i + whole + 1 < x.size(); ++i)
			{
				const double later = x[i + whole] + part * (x[i + whole + 1] - x[i + whole]);
				both += x[i] * later;
				one += x[i] * x[i];
				other += later * later;
			}
			return both / std::sqrt(one * other + 1e-30);
		}

		bool speaks(const char *name, const char *who, const Sound &x, int note)
		{
			const double hz = Tuning::noteFrequency(note), found = PitchDetector::detect(x, DEFAULT_SAMPLE_RATE, hz), off = 1200.0 * std::log2(found / hz);
			double most = 0.0;
			for (const double v : x)
				most = std::max(most, std::abs(v));
			const char *fault = most < HEARD ? "silent" : again(x, 0.5 / found) > SAME ? "an octave up" : again(x, 1.0 / 3.0 / found) > SAME ? "a twelfth up" : std::abs(off) > OUT_OF_TUNE ? "out of tune" : nullptr;
			if (fault != nullptr)
				std::printf("  [FAIL] %s, %s, note %d: %s (%+.0f cents, %.1f dB)\n", name, who, note, fault, off, 20.0 * std::log10(most + 1e-9));
			return fault == nullptr;
		}
	}

	bool DronePresetsTest::run()
	{
		bool ok = true;
		for (const auto &one : INSTRUMENTS)
		{
			int notes = 0;
			for (int key = one.from; key <= one.to; ++key)
				for (const double velocity : {0.3, 0.9})
				{
					ok &= speaks(one.name, "melody", Stage(one.name, 1).held(key, velocity), key);
					++notes;
				}
			for (const auto &drone : Stage(one.name, 0).drones(1).notes)
				if (drone.there())
				{
					ok &= speaks(one.name, "drone", Stage(one.name, 0).held(drone.key, 0.7), drone.note);
					++notes;
				}
			std::printf("  %s: %d notes heard\n", one.name, notes);
		}
		return ok;
	}
}
