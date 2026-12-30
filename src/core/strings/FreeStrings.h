// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <bitset>
#include <memory>
#include "core/piano/DamperConstants.hpp"
#include "core/piano/PianoConstants.hpp"
#include "core/bodies/PassiveModes.h"
#include "models/bodies/NoteMap.hpp"
#include "models/piano/PianoString.hpp"

namespace instrument
{
	class ResonatorBank;

	// Unplayed courses keep just the coherent motion visible to the shared
	// port. No exciter, compressor, room paths or MIDI voices are started.
	class FreeStrings
	{
	public:
		void configure(const NoteMap &map, double sampleRate, double amount);
		void reset();
		void occupy(ResonatorBank &bank);
		void advance(bool lifted, double &force, double &weight);
		void move(double distance);
		void soften(double by) { modes.soften(0, offset.back(), by); }
		double energy() const;

	private:
		void lean(); // a step towards the strength that is wanted
		PassiveModes modes{damper::PASSIVE_CAPACITY};
		std::array<double, piano::KEY_COUNT> weights{}; // of each key on the bridge
		std::array<int, piano::KEY_COUNT + 1> offset{};
		std::array<float, piano::KEY_COUNT> pegs{};
		std::bitset<piano::KEY_COUNT> occupied;
		const PianoString *scale = nullptr;
		const WireLoss *losses = nullptr;
		bool carried = false, wrapped = false; // by another body than its table, on a jawari
		double dt = 0.0, strength = 0.0, wanted = 0.0; // how much of a piano they are, now and once they have followed the knob
		int untilStep = 0; // samples
		int first = piano::KEY_COUNT;
	};
}
