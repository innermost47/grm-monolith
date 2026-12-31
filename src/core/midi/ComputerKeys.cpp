// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/ComputerKeys.h"
#include <algorithm>
#include <utility>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr const char *ON = "computerKeys", *LAYOUT = "computerKeysLayout", *FIRST = "computerKeysFirst", *STRENGTH = "computerKeysStrength";
		constexpr int CHANNEL = 1;
		double now() { return 0.001 * juce::Time::getMillisecondCounterHiRes(); } // as a MIDI device dates its own
	}

	ComputerKeys::ComputerKeys(juce::PropertySet &kept, Send toWhom)
		: settings(kept), send(std::move(toWhom)), on(kept.getBoolValue(ON, false)),
		  wanted(static_cast<KeyLayout>(juce::jlimit(0, static_cast<int>(KeyLayout::Count) - 1, kept.getIntValue(LAYOUT, 0)))), places(wanted),
		  first(juce::jlimit(LOWEST, HIGHEST, kept.getIntValue(FIRST, USUAL) / OCTAVE_SEMITONES * OCTAVE_SEMITONES)),
		  velocity(juce::jlimit(SOFTEST, LOUDEST, kept.getIntValue(STRENGTH, USUAL_STRENGTH)))
	{
		sounding.fill(UP);
	}

	void ComputerKeys::keep(const char *key, int value)
	{
		settings.setValue(key, value);
		++versions;
	}

	void ComputerKeys::turn(bool shouldPlay)
	{
		if (on == shouldPlay)
			return;
		silence();
		on = shouldPlay;
		keep(ON, on ? 1 : 0);
	}

	void ComputerKeys::setLayout(KeyLayout layout)
	{
		silence();
		wanted = layout;
		places = KeyPlaces(layout);
		keep(LAYOUT, static_cast<int>(layout));
	}

	bool ComputerKeys::press(int keyCode)
	{
		const int place = on ? places.placeOf(keyCode) : -1;
		if (place < 0)
			return false;
		if (!std::exchange(down[static_cast<std::size_t>(place)], true))
			begin(place);
		return true;
	}

	void ComputerKeys::begin(int place)
	{
		if (place < KeyPlaces::NOTES)
		{
			const int note = first + place;
			sounding[static_cast<std::size_t>(place)] = note;
			send(juce::MidiMessage::noteOn(CHANNEL, note, static_cast<juce::uint8>(velocity)).withTimeStamp(now()));
		}
		else if (place == KeyPlaces::LowerOctave || place == KeyPlaces::HigherOctave)
			shift(place == KeyPlaces::HigherOctave ? 1 : -1);
		else
			harden(place == KeyPlaces::Louder ? 1 : -1);
	}

	void ComputerKeys::shift(int octaves)
	{
		first = juce::jlimit(LOWEST, HIGHEST, first + octaves * OCTAVE_SEMITONES);
		keep(FIRST, first);
	}

	void ComputerKeys::harden(int steps)
	{
		velocity = juce::jlimit(SOFTEST, LOUDEST, velocity + steps * STEP);
		keep(STRENGTH, velocity);
	}

	void ComputerKeys::lift(std::size_t place)
	{
		if (!std::exchange(down[place], false) || place >= sounding.size())
			return;
		if (const int note = std::exchange(sounding[place], UP); note != UP)
			send(juce::MidiMessage::noteOff(CHANNEL, note).withTimeStamp(now()));
	}

	void ComputerKeys::follow()
	{
		for (std::size_t place = 0; place < down.size(); ++place)
			if (down[place] && (isDown == nullptr || !isDown(static_cast<int>(places.letter(static_cast<int>(place))))))
				lift(place);
	}

	void ComputerKeys::silence()
	{
		for (std::size_t place = 0; place < down.size(); ++place)
			lift(place);
	}

	juce::juce_wchar ComputerKeys::letterOf(int note) const
	{
		const int place = note - first;
		return on && juce::isPositiveAndBelow(place, KeyPlaces::NOTES) ? places.letter(place) : 0;
	}
}
