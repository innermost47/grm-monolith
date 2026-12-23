// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace instrument
{
	class Engine;

	// The keys played on the window's own keyboard, on their way to the audio thread: one writer, one reader, no lock.
	class ScreenKeys
	{
	public:
		static constexpr int EVERYONE = -1;
		void play(int note, float velocity, int module = EVERYONE); // a velocity of 0 lifts the key
		// Joins them to the keys of the block, in its first sample; those meant for one module sound on it alone, whatever keys it is given to.
		void drain(juce::MidiBuffer &midi, Engine &engine);

	private:
		struct Key
		{
			int note = 0;
			float velocity = 0.0f;
			int module = EVERYONE;
		};

		static constexpr int CAPACITY = 128;
		juce::AbstractFifo fifo{CAPACITY};
		std::array<Key, CAPACITY> keys;
	};
}
