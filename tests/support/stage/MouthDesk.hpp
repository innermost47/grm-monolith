// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>
#include "core/bodies/NetworkSolver.h"
#include "core/engine/Engine.h"
#include "core/modules/ParameterRegistry.h"
#include "core/player/speech/SpokenSounds.h"
#include "core/winds/VocalConstants.hpp"
#include "models/midi/Voicing.hpp"
#include "models/modules/Settings.hpp"
#include "support/measure/PitchDetector.h"
#include "support/render/PresetSound.h"

namespace grmtest
{
	using namespace instrument;

	// A singer who says words, under the fingers of a keyboard, and what is heard of it.
	class MouthDesk
	{
	public:
		static constexpr double RATE = 48000.0;
		static constexpr int BLOCK = 48;
		explicit MouthDesk(int singer = 0, float voicing = static_cast<float>(Voicing::Poly)) : settings(ParameterRegistry::defaults()), model(std::make_unique<Model>()), engine(std::make_unique<Engine>()), buffer(2, BLOCK)
		{
			for (const auto &[id, value] : PresetSound::load("Man Singer"))
				settings.values[id] = value;
			set(vocal::STYLE_ID, static_cast<float>(vocal::Words));
			set(vocal::SINGER_ID, static_cast<float>(singer));
			set(vocal::MOUTH_KEYS_ID, 1.0f);
			set("voicing", voicing);
			settings.values["coup_room"] = 3.0f; // small and furnished, or its echo hides that a voice is over
			settings.values["coup_furnish"] = 1.0f;
			engine->prepare(RATE, BLOCK);
			turn();
		}
		void set(const std::string &knob, float value) { settings.values["m1_" + knob] = value; }
		void turn() // the knobs as they are now
		{
			NetworkSolver::solve(settings, RATE, *model);
			engine->updateModel(*model);
		}
		void down(int key, float velocity = 0.5f) { engine->noteOn(key, velocity); }
		void up(int key) { engine->noteOff(key); }
		void hear(double seconds)
		{
			for (int i = static_cast<int>(seconds * RATE / BLOCK); i > 0; --i)
			{
				buffer.clear();
				engine->render(buffer);
				heard.insert(heard.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + BLOCK);
				const int now = engine->shown().says(0);
				if (now >= 0 && (sounds.empty() || sounds.back() != now))
					sounds.push_back(now);
			}
		}
		std::string said() // since the last time it was asked
		{
			std::string all;
			for (int one : sounds)
				all += SpokenSounds::at(one).symbol;
			sounds.clear();
			return all;
		}
		double level(double last) const // dB, of the last seconds
		{
			double sum = 1e-20;
			const auto from = heard.end() - static_cast<std::ptrdiff_t>(last * RATE);
			for (auto i = from; i != heard.end(); ++i)
				sum += *i * *i / (last * RATE);
			return 10.0 * std::log10(sum);
		}
		double off(int note, double last = 0.06, int windows = 9) const // cents
		{
			const double hz = 440.0 * std::pow(2.0, (note - 69) / 12.0);
			double sum = 0.0; // over a vibrato
			for (int k = 0; k < windows; ++k)
			{
				const auto end = heard.end() - static_cast<std::ptrdiff_t>(0.02 * k * RATE);
				sum += 1200.0 * std::log2(PitchDetector::detect({end - static_cast<std::ptrdiff_t>(last * RATE), end}, RATE, hz) / hz) / windows;
			}
			return sum;
		}
		// The voice is over; what is left is the room, that dies away.
		bool over()
		{
			const bool left = notes() == 0;
			const double tail = level(0.1);
			hear(0.6);
			const double later = level(0.1);
			if (!left || (later > tail - 12.0 && later > -100.0))
				std::printf("    %d notes left, %.1f then %.1f dB\n", notes(), tail, later);
			return left && (later <= tail - 12.0 || later <= -100.0);
		}
		int notes() const
		{
			int count = 0;
			for (int v = 0; v < RENDER_VOICES; ++v)
				count += engine->shown().note(0, v) >= 0.0f;
			return count;
		}
		Engine &hands() { return *engine; }

	private:
		Settings settings;
		std::unique_ptr<Model> model;
		std::unique_ptr<Engine> engine;
		juce::AudioBuffer<float> buffer;
		std::vector<double> heard;
		std::vector<int> sounds;
	};
}
