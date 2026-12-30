// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/modules/Model.hpp"
#include "models/modules/Settings.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	// Notes that sound while settings change under them, as the solver answers a hand: a model, then another, between two blocks.
	class ChangeStage
	{
	public:
		using Knobs = std::vector<std::pair<std::string, float>>;
		static constexpr int BLOCK = 256;
		static constexpr double RATE = DEFAULT_SAMPLE_RATE;

		// What is played: keys pressed together.
		struct Playing
		{
			std::vector<int> keys;
			float force = 0.8f;
			double held = 100.0; // s
			bool pedal = false;
			double again = 100.0; // s, when they are pressed once more
			double first = 0.0;	  // s, when they are pressed
		};

		static instrument::Settings with(instrument::Settings settings, const Knobs &knobs)
		{
			for (const auto &[id, value] : knobs)
				settings.values[id] = value;
			return settings;
		}

		// The left channel. Each step takes its settings `every` seconds after the one before, the first `at` seconds after the keys.
		// `before`, when given, is the same without a step: one that has brought nothing after a tenth of a second is not listened to further,
		// nor one that has brought something when that is all one wants to know (`tell`).
		static std::vector<float> play(const instrument::Settings &from, const std::vector<instrument::Settings> &steps, double at, double every, double seconds, const Playing &playing,
									   const std::vector<float> *before = nullptr, bool tell = false)
		{
			auto model = std::make_unique<Model>();
			instrument::NetworkSolver::solve(from, RATE, *model);
			auto engine = std::make_unique<instrument::Engine>();
			engine->prepare(RATE, BLOCK);
			engine->updateModel(*model);
			juce::AudioBuffer<float> buffer(2, BLOCK);
			std::vector<float> wave;
			if (playing.pedal)
				engine->setSustainPedal(true);
			const auto press = [&]
			{
				for (const int key : playing.keys)
					engine->noteOn(key, playing.force);
			};
			std::size_t step = 0;
			bool begun = false, lifted = false, pressed = false;
			for (double now = 0.0; now < seconds; now += BLOCK / RATE)
			{
				if (!begun && now >= playing.first)
				{
					press();
					begun = true;
				}
				if (!lifted && now >= playing.held)
				{
					for (const int key : playing.keys)
						engine->noteOff(key, 0.5f);
					lifted = true;
				}
				if (!pressed && now >= playing.again)
				{
					press();
					pressed = true;
				}
				if (step < steps.size() && now >= at + every * static_cast<double>(step))
				{
					instrument::NetworkSolver::solve(steps[step++], RATE, *model);
					engine->updateModel(*model);
				}
				if (before != nullptr && step == steps.size() && now > at + every * static_cast<double>(steps.size()) + 0.1)
				{
					if (std::equal(wave.begin(), wave.end(), before->begin()))
						return *before;
					before = nullptr;
				}
				buffer.clear();
				engine->render(buffer);
				wave.insert(wave.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + BLOCK);
				if (tell && before != nullptr && !std::equal(wave.end() - BLOCK, wave.end(), before->begin() + static_cast<std::ptrdiff_t>(wave.size()) - BLOCK))
					return wave;
			}
			return wave;
		}

		static double decibels(double level) { return 20.0 * std::log10(level + 1e-12); }
		static double peak(const std::vector<float> &wave, double from, double to)
		{
			double most = 0.0;
			for (auto n = static_cast<std::size_t>(from * RATE); n < std::min(wave.size(), static_cast<std::size_t>(to * RATE)); ++n)
				most = std::max(most, static_cast<double>(std::abs(wave[n])));
			return decibels(most);
		}

		// How much of the sound bends, sample by sample, dB: a crackle does it more than any body.
		static double bend(const std::vector<float> &x, double from, double to)
		{
			double most = 0.0;
			for (auto n = static_cast<std::size_t>(from * RATE); n < std::min(x.size() - 1, static_cast<std::size_t>(to * RATE)); ++n)
				most = std::max(most, bentAt(x, n));
			return decibels(most);
		}

		// How long a sound takes to come back to the same point: a body that a breath or a bow feeds is struck anew each time.
		static double period(const Playing &playing)
		{
			const int lowest = playing.keys.empty() ? 69 : *std::min_element(playing.keys.begin(), playing.keys.end());
			return std::exp2((69 - lowest) / 12.0) / 440.0;
		}

		// The worst crackle, dB: a bend over `usual` (dB) that nothing brought, over those of the moments before it too, `past` seconds of
		// them. A pitch that rises bends more and more: it is not one. `when`, if any: where, ms after `from`.
		static double crackle(const std::vector<float> &x, double from, double to, double usual, double *when = nullptr, double past = 0.0)
		{
			const auto before = static_cast<std::size_t>(std::max(0.003, past) * RATE);
			constexpr std::size_t ITSELF = 3; // samples
			const double floor = std::pow(10.0, usual / 20.0);
			double most = 0.0;
			for (auto n = std::max(static_cast<std::size_t>(from * RATE), before + 1); n < std::min(x.size() - 1, static_cast<std::size_t>(to * RATE)); ++n)
			{
				const double bent = bentAt(x, n);
				if (bent <= most * floor)
					continue;
				double brought = floor;
				for (std::size_t i = n - before; i < n - ITSELF; ++i)
					brought = std::max(brought, bentAt(x, i));
				if (bent / brought > most)
				{
					most = bent / brought;
					if (when != nullptr)
						*when = 1000.0 * (static_cast<double>(n) / RATE - from);
				}
			}
			return decibels(most);
		}

	private:
		static double bentAt(const std::vector<float> &x, std::size_t n) { return std::abs(static_cast<double>(x[n + 1]) - 2.0 * x[n] + x[n - 1]); }
		using Model = instrument::Model;
	};
}
