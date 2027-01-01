// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <map>
#include <memory>
#include <juce_audio_devices/juce_audio_devices.h>

namespace instrument
{
	// The MIDI outputs of the system, each opened once whoever needs it: many drivers refuse a second time. Interface thread; what is
	// given back may send from any thread.
	class MidiPorts
	{
	public:
		using Send = std::function<void(const juce::MidiMessage &)>;
		using Open = std::function<Send(const juce::String &id)>;
		static Send open(const juce::String &id); // nothing when it cannot be
	};
}
