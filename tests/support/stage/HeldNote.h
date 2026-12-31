// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "core/engine/ModularVoice.h"
#include "core/modules/ParameterRegistry.h"

namespace grmtest
{
	// One module on its own, one note held, and the hand of whoever plays it. Nothing of the mixer nor of the room.
	class HeldNote
	{
	public:
		using Sound = std::vector<double>;
		HeldNote();
		void set(const std::string &suffix, double value);
		void load(const char *preset); // its first module, which nothing moves
		void play(int key, double velocity);
		void turn(); // the knobs that were set, under the note
		bool tie(int key, double velocity); // the next key, in the same breath
		Sound hear(double seconds);
		void at(double beat) { place = beat; } // where the music is
		Sound settle(double wheel); // the modulation wheel there, once the note is steady
		instrument::HandControls &hand() { return voice->hand(0); }

		static double level(const Sound &sound); // dB
		static double partial(const Sound &sound, double hz);
		static double share(const Sound &sound, double low, double high); // dB of the whole

	private:
		void solve();
		double place = 0.0; // quarter notes
		instrument::Settings settings = instrument::ParameterRegistry::defaults();
		std::unique_ptr<instrument::Model> model = std::make_unique<instrument::Model>();
		std::unique_ptr<instrument::ModularVoice> voice = std::make_unique<instrument::ModularVoice>();
	};
}
