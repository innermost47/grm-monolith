// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <vector>
#include "core/FeelReading.h"
#include "core/IntensityLaw.hpp"
#include "models/DiceRegister.hpp"
#include "models/DiceThrow.hpp"

namespace instrument
{
	// How the next notes of a track are drawn: as intense as Feel stands on a module that follows the others, as usual on any other, and
	// in the register it was in. On the thread of the interface.
	class DiceHand
	{
	public:
		DiceHand(const juce::AudioProcessorValueTreeState &state, const SequencerData &sequencer) : data(sequencer), feel(state, sequencer), registers(PatternId::COUNT) {}

		double intensity(int track) const { return feel.effort(track).value_or(IntensityLaw::USUAL); }
		// Dice that play by themselves carry on from what is there.
		DiceThrow of(int track) const { return {intensity(track), data.diceAuto.load() && data.drawOf(track).joins.load()}; }
		DiceRegister &registerOf(int track) { return registers[static_cast<std::size_t>(data.shown(track).index())]; }
		void forget() { std::fill(registers.begin(), registers.end(), DiceRegister{}); }

	private:
		const SequencerData &data;
		const FeelReading feel;
		std::vector<DiceRegister> registers;
	};
}
