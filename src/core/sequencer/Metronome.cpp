// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/Metronome.h"
#include <algorithm>
#include <cmath>
#include <memory>
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/MaterialId.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/sequencer/SongPlace.hpp"

namespace instrument
{
	namespace
	{
		constexpr int FIRST_NOTE = 91, OTHER_NOTE = 84;
		constexpr double CLICK_SECONDS = 0.12, FADE_SECONDS = 0.03;
	}

	std::vector<float> Metronome::strike(int note, double sampleRate)
	{
		auto settings = ParameterRegistry::defaults();
		for (int m = 1; m < NUM_MODULES; ++m)
			settings.values[ParameterRegistry::modulePrefix(m) + "geom"] = static_cast<float>(GEOM_OFF);
		settings.values["m1_geom"] = static_cast<float>(GEOM_BAR);
		settings.values["m1_material"] = static_cast<float>(MATERIAL_ROSEWOOD);
		settings.values["m1_exciter"] = static_cast<float>(ExciterStrike);
		settings.values["m1_keytrack"] = 1.0f;
		settings.values[ROOM_ON_ID] = 0.0f;
		const auto model = std::make_unique<Model>();
		const auto engine = std::make_unique<Engine>();
		const int length = static_cast<int>(CLICK_SECONDS * sampleRate), fade = static_cast<int>(FADE_SECONDS * sampleRate);
		juce::AudioBuffer<float> audio(2, length);
		audio.clear();
		engine->prepare(sampleRate, length);
		if (!NetworkSolver::solve(settings, sampleRate, *model) || !engine->updateModel(*model))
			return {};
		engine->noteOn(note, 1.0f);
		engine->render(audio);
		const float peak = audio.getMagnitude(0, 0, length);
		if (!(peak > 0.0f))
			return {};
		audio.applyGain(LEVEL / peak);
		audio.applyGainRamp(length - fade, fade, 1.0f, 0.0f);
		return {audio.getReadPointer(0), audio.getReadPointer(0) + length};
	}

	void Metronome::prepare(double sampleRate)
	{
		sounding = nullptr;
		if (sampleRate == rate || sampleRate <= 0.0)
			return;
		rate = sampleRate;
		first = strike(FIRST_NOTE, rate);
		other = strike(OTHER_NOTE, rate);
	}

	void Metronome::render(const OutputBuses &buses, const TransportState &transport, int samples, bool on)
	{
		const double beat = SongPlace::beatQuarters(transport.grid), perSample = rate > 0.0 ? transport.bpm / (SECONDS_PER_MINUTE * rate) / beat : 0.0;
		const double start = (transport.ppq - transport.barOrigin) / beat;
		double next = on && transport.playing && perSample > 0.0 ? std::ceil(start - SongPlace::EARLY) : 1e30;
		for (int i = 0; i < samples; ++i)
		{
			if (next < 1e30 && start + (i + 0.5) * perSample >= next)
			{
				const int numerator = transport.grid.numerator();
				sounding = static_cast<long long>(next) % numerator == 0 ? &first : &other;
				position = 0;
				next += 1.0;
			}
			if (sounding == nullptr)
				continue;
			if (position >= sounding->size())
			{
				sounding = nullptr;
				continue;
			}
			const float click = (*sounding)[position++];
			for (auto *out : {buses.mainLeft, buses.mainRight})
				if (out != nullptr)
					out[i] = std::clamp(out[i] + click, -1.0f, 1.0f);
		}
	}
}
