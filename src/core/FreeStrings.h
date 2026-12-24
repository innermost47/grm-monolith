// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <bitset>
#include <memory>
#include "core/DamperConstants.hpp"
#include "core/PianoConstants.hpp"
#include "core/PassiveModes.h"
#include "models/NoteMap.hpp"
#include "models/PianoString.hpp"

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
		double energy() const;

	private:
		PassiveModes modes{damper::PASSIVE_CAPACITY};
		std::array<double, piano::KEY_COUNT> weights{}; // of each key on the bridge
		std::array<int, piano::KEY_COUNT + 1> offset{};
		std::array<float, piano::KEY_COUNT> pegs{};
		std::bitset<piano::KEY_COUNT> occupied;
		const PianoString *scale = nullptr;
		const WireLoss *losses = nullptr;
		bool carried = false, wrapped = false; // by another body than its table, on a jawari
		double dt = 0.0, strength = 0.0;
		int first = piano::KEY_COUNT;
	};
}
