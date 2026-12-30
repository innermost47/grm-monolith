// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "models/light/StringsLight.hpp"

namespace instrument
{
	namespace light
	{
		constexpr double LOWEST_HZ = 20.0;
		constexpr int PER_OCTAVE = 24, PITCHES = 10 * PER_OCTAVE;

		// Which of the PITCHES a frequency falls on; outside of them beyond what is heard.
		inline int pitchOf(double hz) { return static_cast<int>(std::floor(PER_OCTAVE * std::log2(hz / LOWEST_HZ) + 0.5)); }
		inline double hzOf(double pitch) { return LOWEST_HZ * std::exp2(pitch / PER_OCTAVE); }
	}

	// What a module sounds, pitch by pitch: the numbers the ear hears are the ones the window turns into light.
	struct ModuleLight
	{
		struct Pitch
		{
			float power = 0.0f;				 // mean square of the sound there, as the meter of the module shows it with the master at 0 dB
			float hz = 0.0f, loudest = 0.0f; // of its loudest mode, and the power of that one
			int mode = 0;					 // its rank in the body, from the lowest
		};
		std::array<Pitch, light::PITCHES> pitches{};
		StringsLight strings;
		unsigned strokes = 0; // received so far

		void add(double hz, double power, int mode)
		{
			const int at = light::pitchOf(hz);
			if (at < 0 || at >= light::PITCHES)
				return;
			auto &pitch = pitches[static_cast<std::size_t>(at)];
			const auto heard = static_cast<float>(power);
			pitch.power += heard;
			if (heard <= pitch.loudest)
				return;
			pitch.loudest = heard;
			pitch.hz = static_cast<float>(hz);
			pitch.mode = mode;
		}

		void scale(float by)
		{
			for (auto &pitch : pitches)
			{
				pitch.power *= by;
				pitch.loudest *= by;
			}
			strings.scale(by);
		}
	};

	struct SoundLight
	{
		std::array<ModuleLight, NUM_MODULES> modules{};
	};
}
