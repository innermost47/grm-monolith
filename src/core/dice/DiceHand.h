// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <utility>
#include <vector>
#include "core/feel/FeelReading.h"
#include "core/dice/IntensityLaw.hpp"
#include "models/dice/DiceRegister.hpp"

namespace instrument
{
	// How the next notes of a track are drawn: as intense as Feel stands on a module that follows the others, as usual on any other, and
	// in the register it was in. On the thread of the interface.
	class DiceHand
	{
	public:
		DiceHand(const juce::AudioProcessorValueTreeState &state, const SequencerData &sequencer) : data(sequencer), feel(state, sequencer), registers(PatternId::COUNT) {}

		double intensity(int track) const { return feel.effort(track).value_or(IntensityLaw::USUAL); }
		DiceRegister &registerOf(int track)
		{
			if (const auto loaded = data.diceSession.load(); std::exchange(session, loaded) != loaded)
				std::fill(registers.begin(), registers.end(), DiceRegister{});
			return registers[static_cast<std::size_t>(data.shown(track).index())];
		}

	private:
		const SequencerData &data;
		const FeelReading feel;
		std::vector<DiceRegister> registers;
		unsigned session = 0; // whose registers they are
	};
}
