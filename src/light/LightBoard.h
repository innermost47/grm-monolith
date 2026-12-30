// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "models/bodies/SolvedBodies.hpp"
#include "models/light/SoundLight.hpp"

namespace instrument::light
{
	// What the window knows of each module's light, brought up to date once per refresh: every drawing reads it here.
	class LightBoard
	{
	public:
		static constexpr int RINGS = 16;

		struct Module
		{
			std::array<float, PITCHES> level{};	 // of what sounds at each pitch: 0 in the dark, 1 as bright as it gets
			std::array<float, PITCHES> resting{}; // the same if the body were struck: what it is made for
			std::array<float, PITCHES> hz{};
			std::array<int, PITCHES> mode{};	// its rank in the body
			std::array<double, RINGS> ages{};	// s since its last strokes, the latest first; negative: none
			float loudness = 0.0f;				// 0 to 1, of all it sounds
			float fundamental = 0.0f;			// Hz, of the lowest of its modes that sounds; 0 in silence
			std::array<NoteFade, MIDI_KEY_COUNT> fades{}; // how each key dies away
			StringsLight strings;				// what each of its strings sounds, as a share of the whole
		};

		LightBoard();
		// `latest`: nullptr when nothing new was told.
		void take(const SoundLight *latest, double elapsedSeconds);
		void rest(const SolvedBodies &bodies);
		unsigned solves() const { return rested; } // how many times rest() was told
		const Module &operator[](int module) const { return modules[static_cast<std::size_t>(module)]; }

		static float levelOf(float power); // from a mean square at the output

	private:
		std::array<Module, NUM_MODULES> modules;
		std::array<unsigned, NUM_MODULES> counted{};
		bool counting = false;
		unsigned rested = 0;
	};
}
