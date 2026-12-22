// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <juce_audio_basics/juce_audio_basics.h>

namespace instrument
{
	// The keys played on the window's own keyboard, on their way to the audio thread: one writer, one reader, no lock.
	class ScreenKeys
	{
	public:
		void play(int note, float velocity) { push(note, velocity); } // a velocity of 0 lifts the key
		// Joins them to the keys of the block, in its first sample.
		void drain(juce::MidiBuffer &midi);

	private:
		struct Key
		{
			int note = 0;
			float velocity = 0.0f;
		};
		void push(int note, float velocity);

		static constexpr int CAPACITY = 128;
		juce::AbstractFifo fifo{CAPACITY};
		std::array<Key, CAPACITY> keys;
	};
}
