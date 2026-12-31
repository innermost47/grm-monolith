// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <functional>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_data_structures/juce_data_structures.h>
#include "core/midi/KeyPlaces.h"
#include "models/midi/MidiDevice.hpp"

namespace instrument
{
	// The keyboard of the computer as one more controller of the Standalone, chosen module by module like the others. A key that is down
	// keeps the note it began, whatever octave is chosen meanwhile. Interface thread.
	class ComputerKeys
	{
	public:
		using Send = std::function<void(const juce::MidiMessage &)>;
		std::function<bool(int keyCode)> isDown; // as the system says; those who show the window give it
		ComputerKeys(juce::PropertySet &settings, Send send);
		~ComputerKeys() { silence(); }

		static MidiDevice device() { return {"computer-keys", "Computer keyboard"}; }
		bool isOn() const { return on; }
		void turn(bool shouldPlay);
		KeyLayout layout() const { return wanted; }
		void setLayout(KeyLayout layout);

		bool press(int keyCode); // whether it is one of those that play; a key held down repeats itself, and is heard once
		void follow(); // lets go those that are up
		void silence();

		void shift(int octaves);
		void harden(int steps);
		int lowest() const { return first; } // the note of the first key
		int strength() const { return velocity; } // of 127
		juce::juce_wchar letterOf(int note) const; // 0 for a note no key plays
		juce::juce_wchar letter(KeyPlaces::Place place) const { return places.letter(place); }
		int version() const { return versions; } // moves with whatever shows

	private:
		void begin(int place);
		void lift(std::size_t place);
		void keep(const char *key, int value);
		static constexpr int UP = -1, LOWEST = 24, HIGHEST = 96, USUAL = 60, SOFTEST = 15, LOUDEST = 127, STEP = 16, USUAL_STRENGTH = 95;

		juce::PropertySet &settings;
		const Send send;
		bool on;
		KeyLayout wanted;
		KeyPlaces places;
		int first, velocity; // of the first key; of them all
		int versions = 0;
		std::array<int, KeyPlaces::NOTES> sounding; // the note each key began
		std::array<bool, KeyPlaces::COUNT> down{};
	};
}
