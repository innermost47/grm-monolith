// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/FluteTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/FluteConstants.hpp"
#include "core/Flutes.h"
#include "core/ModularVoice.h"
#include "core/NetworkSolver.h"
#include "core/NoteScaling.h"
#include "core/ParameterRegistry.h"
#include "core/Tuning.h"
#include "support/PitchDetector.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		using namespace instrument;

		constexpr double SPOKEN_BY_SECONDS = 0.15, WINDOW_SECONDS = 0.25;

		bool check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		bool solve(int id, Model &model, double breath = flutes::NEUTRAL_BREATH)
		{
			const auto &spec = flutes::SPECS[id];
			auto settings = ParameterRegistry::defaults();
			const auto set = [&](const char *suffix, double value) { settings.values.at(ParameterRegistry::modulePrefix(0) + suffix) = static_cast<float>(value); };
			set("geom", spec.geom);
			set("exciter", ExciterBlow);
			set(flutes::PARAMETER, id);
			set("size", Flutes::length(spec));
			set("thickness", spec.bore);
			set("shape", breath);
			set("pos", PARAM_POSITION_MIN);
			set("pickup", spec.geom == GEOM_CLOSED_TUBE ? PARAM_POSITION_MAX : PARAM_POSITION_MIN);
			set("force", flutes::FORCE);
			settings.values.at("m2_geom") = GEOM_OFF;
			return NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, model);
		}

		double level(const std::vector<double> &x)
		{
			double sum = 0.0;
			for (double v : x)
				sum += v * v;
			return 10.0 * std::log10(sum / static_cast<double>(x.size()) + 1e-30);
		}

		// Module 1 over WINDOW_SECONDS, from where the voice is.
		std::vector<double> listen(ModularVoice &voice, const Model &model, double seconds = WINDOW_SECONDS)
		{
			std::vector<double> out(static_cast<std::size_t>(seconds * DEFAULT_SAMPLE_RATE));
			for (auto &sample : out)
			{
				voice.tick(model);
				sample = voice.getModuleOutput(0);
			}
			return out;
		}

		// Amplitude of one frequency, Hann windowed.
		double partial(const std::vector<double> &x, double hz)
		{
			double re = 0.0, im = 0.0;
			for (std::size_t i = 0; i < x.size(); ++i)
			{
				const double w = 0.5 - 0.5 * std::cos(2.0 * PI * i / x.size()), a = 2.0 * PI * hz * i / DEFAULT_SAMPLE_RATE;
				re += w * x[i] * std::cos(a);
				im += w * x[i] * std::sin(a);
			}
			return std::hypot(re, im);
		}
	}

	bool FluteTest::run()
	{
		bool ok = check(std::abs(Flutes::length(flutes::SPECS[FluteShakuhachi]) / 0.545 - 1.0) < 0.06, "the shakuhachi in D is about 545 mm long");
		ok &= check(std::abs(Flutes::length(flutes::SPECS[FluteNey]) / 0.600 - 1.0) < 0.06, "the ney in D is about 600 mm long");
		ok &= check(std::abs(Flutes::length(flutes::SPECS[FluteQuena]) / 0.376 - 1.0) < 0.15, "the quena in G is about 376 mm long");

		auto model = std::make_unique<Model>();
		auto voice = std::make_unique<ModularVoice>();
		double evenOfPan = 0.0, evenOfQuena = 0.0;
		for (int id = FluteFree + 1; id < FluteCount; ++id)
		{
			const auto &spec = flutes::SPECS[id];
			if (!solve(id, *model))
				return check(false, spec.name);
			const auto low = NoteScaling::apply(model->modules[0], model->noteMaps[0], Tuning::noteFrequency(spec.lowest));
			const auto high = NoteScaling::apply(model->modules[0], model->noteMaps[0], Tuning::noteFrequency(spec.lowest + 24));
			const bool bores = id == FlutePan ? high.thickness < 0.8 * low.thickness : std::abs(high.thickness / low.thickness - 1.0) < 1e-6;

			double worst = 0.0, quietest = 0.0;
			for (int step : {0, 7, 12, 24})
			{
				const double hz = Tuning::noteFrequency(spec.lowest + step);
				voice->start(*model, spec.lowest + step, 0.7, DEFAULT_SAMPLE_RATE);
				listen(*voice, *model, SPOKEN_BY_SECONDS);
				const auto early = listen(*voice, *model), late = listen(*voice, *model);
				worst = std::max(worst, std::abs(1200.0 * std::log2(PitchDetector::detect(late, DEFAULT_SAMPLE_RATE, hz) / hz)));
				quietest = std::min(quietest, level(early) - level(late));
				if (step == 0)
					(id == FlutePan ? evenOfPan : evenOfQuena) = id == FlutePan || id == FluteQuena
						? 20.0 * std::log10(partial(late, 2.0 * hz) / partial(late, hz)) : evenOfQuena;
			}
			std::printf("  %-22s %3.0f cents off at most, %5.1f dB behind at %.0f ms\n", spec.name, worst, quietest, SPOKEN_BY_SECONDS * 1e3);
			ok &= check(bores && worst < 8.0 && quietest > -4.0, "its bore holds, it speaks quickly and in tune");
		}
		std::printf("  second harmonic: pan flute %.0f dB, quena %.0f dB\n", evenOfPan, evenOfQuena);
		ok &= check(evenOfPan < evenOfQuena - 12.0, "a stopped pipe has next to no even harmonics");

		// The breath knob: turbulence between the harmonics, not a louder note.
		double between[2], whole[2];
		for (int i = 0; i < 2; ++i)
		{
			if (!solve(FluteNey, *model, i))
				return false;
			const double hz = Tuning::noteFrequency(69);
			voice->start(*model, 69, 0.7, DEFAULT_SAMPLE_RATE);
			listen(*voice, *model, 0.4);
			const auto x = listen(*voice, *model, 1.0);
			double sum = 0.0;
			for (double k = 1.3; k < 4.7; k += 0.02)
				if (std::abs(k - std::round(k)) > 0.2)
					sum += std::pow(partial(x, k * hz), 2);
			between[i] = 10.0 * std::log10(sum);
			whole[i] = level(x);
		}
		std::printf("  breath from least to most: %+.1f dB between the harmonics, %+.1f dB overall\n", between[1] - between[0], whole[1] - whole[0]);
		ok &= check(between[1] - between[0] > 15.0 && std::abs(whole[1] - whole[0]) < 4.0, "the breath knob adds air around the note");
		return ok;
	}
}
