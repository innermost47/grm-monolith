// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ScreenKeys.h"

namespace instrument
{
	void ScreenKeys::push(int note, float velocity)
	{
		const auto slot = fifo.write(1);
		slot.forEach([&](int index) { keys[static_cast<std::size_t>(index)] = {note, velocity}; });
	}

	void ScreenKeys::drain(juce::MidiBuffer &midi)
	{
		const auto ready = fifo.read(fifo.getNumReady());
		ready.forEach([&](int index)
		{
			const auto &key = keys[static_cast<std::size_t>(index)];
			midi.addEvent(key.velocity > 0.0f ? juce::MidiMessage::noteOn(1, key.note, key.velocity) : juce::MidiMessage::noteOff(1, key.note), 0);
		});
	}
}
