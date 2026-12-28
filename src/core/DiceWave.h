// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <vector>
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>
#include "models/DiceRegister.hpp"
#include "models/DiceThrow.hpp"
#include "models/SequencerData.h"

namespace instrument
{
	// How intense the next notes drawn on a track are. Its knob says so or, on the wave that the tracks share, how high it goes there; another
	// says how low. A
	// notch goes by when a track that has thrown on it throws again: tracks drawn together stay together. On the thread of the interface.
	class DiceWave
	{
	public:
		DiceWave(const juce::AudioProcessorValueTreeState &itsState, const SequencerData &sequencer) : state(itsState), data(sequencer), registers(PatternId::COUNT), themes(PatternId::COUNT, NEVER) {}

		void meet(unsigned tracks); // about to be drawn, one bit each
		void turn();				// the next notch, unless nobody has thrown on this one
		void forget() { std::fill(registers.begin(), registers.end(), DiceRegister{}); rest(); }
		void rest();				// back to its start, going on from whatever the tracks have
		bool starts() const { return waves > 0 && phase <= 0.0; } // a new one: everything may be new

		double intensity(int track) const;
		DiceThrow of(int track) const;
		void thrown(int track);
		DiceRegister &registerOf(int track) { return registers[indexOf(track)]; }

	private:
		static constexpr int NEVER = -1;
		std::size_t indexOf(int track) const { return static_cast<std::size_t>(data.shown(track).index()); }
		double level() const; // 0 at rest, 1 on its crest
		double setting(const juce::String &id) const { return state.getRawParameterValue(id)->load(); }
		bool rides(int track) const { return data.drawOf(track).wave.load(); }

		bool goesAlong(int track) const { return rides(track) || (data.diceAuto.load() && data.drawOf(track).joins.load()); } // from throw to throw: dice that play by themselves carry on

		const juce::AudioProcessorValueTreeState &state;
		const SequencerData &data;
		double phase = 0.0; // in the wave, 0 to 1
		int waves = 0;		// gone by
		unsigned drawn = 0; // on this notch
		std::vector<DiceRegister> registers;
		std::vector<int> themes; // the wave each one last threw in
	};
}
