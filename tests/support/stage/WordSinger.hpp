// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <memory>
#include <vector>
#include "core/engine/ModularVoice.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/winds/VocalSolver.h"

namespace grmtest
{
	using namespace instrument;

	inline Syllable syllable(std::initializer_list<const char *> before, std::initializer_list<const char *> vowels, std::initializer_list<const char *> after = {})
	{
		Syllable s;
		const auto fill = [](Syllable::Group &group, std::initializer_list<const char *> symbols)
		{
			std::size_t i = 0;
			for (const char *symbol : symbols)
				group[i++].which = static_cast<std::int8_t>(SpokenSounds::find(symbol));
		};
		fill(s.before, before);
		fill(s.vowels, vowels);
		fill(s.after, after);
		return s;
	}

	// One person who says words on the notes of one voice of the engine, and what was heard of them.
	class WordSinger
	{
	public:
		static constexpr double RATE = 48000.0;
		WordSinger(int who, vocal::Style style) : model(std::make_unique<Model>()), voice(std::make_unique<ModularVoice>())
		{
			for (auto &module : model->modules)
				module.geom = GEOM_OFF;
			auto &body = model->modules[0];
			body.geom = GEOM_VOCAL_TRACT;
			body.exciter = ExciterVoice;
			body.outMix = 1.0;
			body.vocal = VocalSolver::solve(style, 1);
			body.singer = who;
			body.size = vocal::TRACT_LENGTHS[who];
			voice->arm(*model, RATE);
		}
		SpeechManner &manner() { return model->modules[0].vocal.manner; }
		void sing(int note, const Syllable &words, double lead = Utterance::AT_ONCE, double velocity = 0.8)
		{
			voice->triggerModule(0, note, velocity, *model, RATE);
			voice->say(0, words, lead);
		}
		void slide(int note, const Syllable &words, double lead = Utterance::AT_ONCE)
		{
			voice->glideModule(*model, 0, note);
			voice->say(0, words, lead);
		}
		void leave() { voice->releaseModule(0); }
		void hear(double seconds)
		{
			for (int i = static_cast<int>(seconds * RATE); i > 0; --i)
			{
				voice->tick(*model);
				heard.push_back(voice->getModuleOutput(0));
			}
		}
		double now() const { return static_cast<double>(heard.size()) / RATE; }
		const Speaker *speaker() const { return voice->speaker(0); }
		bool sounds() const { return voice->isActive(); }
		std::vector<double> part(double from, double to) const
		{
			const auto at = [this](double t) { return heard.begin() + static_cast<std::ptrdiff_t>(std::min<double>(t * RATE, static_cast<double>(heard.size()))); };
			return {at(from), at(to)};
		}
		double level(double from, double to) const // dB
		{
			double sum = 1e-20;
			const auto some = part(from, to);
			for (double x : some)
				sum += x * x / static_cast<double>(some.size());
			return 10.0 * std::log10(sum);
		}
		double crest() const
		{
			double most = 0.0;
			for (double x : heard)
				most = std::max(most, std::isfinite(x) ? std::abs(x) : 1e9);
			return most;
		}

	private:
		std::unique_ptr<Model> model;
		std::unique_ptr<ModularVoice> voice;
		std::vector<double> heard;
	};
}
