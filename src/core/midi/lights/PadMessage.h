// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <string>
#include <juce_audio_basics/juce_audio_basics.h>

namespace instrument
{
	// A MIDI message as the artist writes it for a controller: bytes in hexadecimal, and letters for what changes from a pad to the next.
	// S: what this pad sends itself (a note or a controller, with its channel), N: its number, H: its channel from 0, P: its place from the
	// first pad, V: the value that is asked. They add up with a number: 70+P.
	class PadMessage
	{
	public:
		struct Pad
		{
			bool control = false;
			int channel = 1, number = 0, place = 0;
		};
		// Nothing for what is no message, or not for this pad.
		static std::optional<juce::MidiMessage> of(const std::string &text, const Pad &pad, int value);
		static bool isSound(const std::string &text); // it says something for an ordinary pad
		static constexpr const char *LETTERS = "S: what the pad sends, N: its number, H: its channel from 0, P: its place from the first pad, V: the value. 70+P adds them up.";
	};
}
