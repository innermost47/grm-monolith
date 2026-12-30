// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/LightRig.h"
#include <algorithm>
#include <juce_audio_basics/juce_audio_basics.h>
#include "core/bodies/BodyConstants.hpp"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"

namespace grmtest
{
	using namespace instrument;

	namespace
	{
		constexpr double LISTENED = 0.05; // s, about what the meter averages
		constexpr double BPM = 120.0;
	}

	LightRig::LightRig(const Knobs &knobs)
	{
		auto s = ParameterRegistry::defaults();
		s.values["m1_geom"] = static_cast<float>(GEOM_STRING);
		s.values["m1_exciter"] = static_cast<float>(ExciterPluck);
		s.values[std::string("m1_") + body::KIND_ID] = static_cast<float>(BodyNone);
		s.values["m2_geom"] = 0.0f;
		s.values["m1_out_mix"] = 0.5f;
		s.values["m1_distance"] = 1.0f; // m, where it is heard as loud as its meter shows
		s.values["coup_1_2"] = 0.0f;
		s.values[ROOM_ON_ID] = 0.0f;
		for (const auto &[id, value] : knobs)
			s.values.at("m1_" + id) = value;
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		NetworkSolver::solve(s, DEFAULT_SAMPLE_RATE, *model);
		engine->updateModel(*model);
	}

	void LightRig::play(double seconds, int block)
	{
		juce::AudioBuffer<float> buffer(RENDER_CHANNELS, block);
		pictures = 0;
		sound.clear();
		const int blocks = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE / block), last = std::max(1, static_cast<int>(LISTENED * DEFAULT_SAMPLE_RATE / block));
		double sum = 0.0;
		for (int b = 0; b < blocks; ++b)
		{
			buffer.clear();
			engine->beginBlock({rolling, quarters, BPM});
			engine->renderRange(buffer, 0, block);
			engine->endBlock();
			if (rolling)
				quarters += block / DEFAULT_SAMPLE_RATE * BPM / 60.0;
			sound.insert(sound.end(), buffer.getReadPointer(0), buffer.getReadPointer(0) + block);
			if (b >= blocks - last)
				for (int i = 0; i < block; ++i)
					for (int c = 0; c < RENDER_CHANNELS; ++c)
						sum += static_cast<double>(buffer.getSample(c, i)) * buffer.getSample(c, i);
			if (const auto *now = engine->readLight())
			{
				seen = *now;
				++pictures;
			}
		}
		power = sum / (last * block);
	}

	double LightRig::whole() const
	{
		double sum = 0.0;
		for (const auto &pitch : light().pitches)
			sum += pitch.power;
		return sum;
	}

	float LightRig::at(double hz) const
	{
		float most = 0.0f;
		const int middle = light::pitchOf(hz);
		for (int p = middle - 1; p <= middle + 1; ++p)
			most = std::max(most, light().pitches[static_cast<std::size_t>(p)].power);
		return most;
	}
}
