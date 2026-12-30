// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/winds/FluteTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/Flutes.h"
#include "core/engine/ModularVoice.h"
#include "core/bodies/NetworkSolver.h"
#include "core/bodies/NoteScaling.h"
#include "core/modules/ParameterRegistry.h"
#include "core/winds/PipeMembrane.h"
#include "core/tuning/Tuning.h"
#include "support/measure/PitchDetector.h"
#include "support/reference/TestConstants.hpp"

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
			for (const auto &knob : flutes::JET)
				set(knob.id, spec.jet.*knob.value * knob.shown);
			set(flutes::PIPES_ID, spec.jet.pipes);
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

		// A breath slides along one pipe, never from one to the next.
		for (const int id : {FluteConcert, FlutePan})
		{
			if (!solve(id, *model))
				return false;
			auto player = std::make_unique<ModularVoice>();
			player->start(*model, 72, 0.7, DEFAULT_SAMPLE_RATE);
			listen(*player, *model, 0.1);
			ok &= check(player->glideModule(*model, 0, 76) == (id != FlutePan), "only a single pipe slides from note to note");
		}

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

		// The film alone, under a sine of `pascals`: the answer at that frequency, and the third harmonic over it.
		const auto shake = [](double hz, double pascals, double &third)
		{
			PipeMembrane film;
			// A jet as loud as the reference makes the bank's units those of a real flute.
			film.tune(0.0065, 1000.0, 1.0, DEFAULT_SAMPLE_RATE);
			const double unit = pascals * flutes::LOUD_SWING / flutes::LOUD_PRESSURE;
			std::vector<double> x(static_cast<std::size_t>(0.2 * DEFAULT_SAMPLE_RATE));
			for (std::size_t n = 0; n < x.size() + 4800; ++n)
			{
				const double y = film.tick(unit * std::sin(2.0 * PI * hz * n / DEFAULT_SAMPLE_RATE));
				if (n >= 4800)
					x[n - 4800] = y;
			}
			const double a = partial(x, hz);
			third = 20.0 * std::log10(partial(x, 3.0 * hz) / a);
			return a / unit;
		};
		double soft = 0.0, loud = 0.0, unused = 0.0;
		const double low = shake(1000.0, 1.0, soft), peak = shake(flutes::MEMBRANE_HZ, 1.0, unused), high = shake(8000.0, 1.0, unused);
		shake(1000.0, flutes::LOUD_PRESSURE, loud);
		std::printf("  film: %.1f dB at 4 kHz over 1 kHz, %.1f dB over 8 kHz; third harmonic of 1 kHz %.0f dB at 1 Pa, %.0f dB loud\n",
			20.0 * std::log10(peak / low), 20.0 * std::log10(peak / high), soft, loud);
		ok &= check(peak > 10.0 * low && peak > 2.0 * high, "the film rings at its measured resonance");
		ok &= check(loud > soft + 60.0 && loud > -30.0, "pushed hard, it buzzes");
		ok &= check(std::isfinite(shake(200.0, 100.0 * flutes::LOUD_PRESSURE, unused)), "however hard, it stays bounded");

		// On the dizi, against the same pipe without its film: the band of the film, over the fundamental.
		const auto brightness = [&](int jet, double velocity)
		{
			solve(FluteDizi, *model, 0.0);
			model->modules[0].jet = flutes::SPECS[jet].jet;
			const double hz = Tuning::noteFrequency(74);
			voice->start(*model, 74, velocity, DEFAULT_SAMPLE_RATE);
			listen(*voice, *model, 0.4);
			const auto x = listen(*voice, *model, 0.5);
			double sum = 0.0;
			for (int k = 1; k * hz < 9000.0; ++k)
				sum += k * hz > 3000.0 ? std::pow(partial(x, k * hz), 2) : 0.0;
			return 10.0 * std::log10(sum) - 20.0 * std::log10(partial(x, hz));
		};
		const double dizi = brightness(FluteDizi, 1.0), plain = brightness(FluteConcert, 1.0);
		std::printf("  3 to 9 kHz over the fundamental: dizi %.0f dB, without its film %.0f dB\n", dizi, plain);
		ok &= check(dizi > plain + 10.0, "the film gives the dizi its shine");
		return ok;
	}
}
