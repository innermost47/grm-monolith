// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include "models/room/RoomKeyShape.hpp"

namespace instrument
{
	// Writes how far a module stands for each key. A curve that a hand draws on is copied first, so that only what the hand
	// passes over changes. One pen, one gesture: the host records it until the pen is gone.
	class RoomKeyPen
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		RoomKeyPen(State &state, int module);
		~RoomKeyPen();

		static RoomKeyShape read(const State &state, int module); // as it is heard, the phase of the room included

		void choose(int curve); // a ready-made one, or the present one to draw on
		// A stroke between two keys, from a height to another: 0 near, 1 far. The point nearest to its end is always moved.
		void draw(double fromKey, double fromHeight, double toKey, double toHeight);
		void reset(); // to its zone, once along the keyboard

	private:
		void write(const juce::String &suffix, double value);
		State &state;
		const int module;
		const juce::String prefix;
		std::vector<juce::RangedAudioParameter *> held;
	};
}
