// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/ScreenKeys.h"
#include "core/engine/Engine.h"

namespace instrument
{
	void ScreenKeys::play(int note, float velocity, int module, const StepTouch &touch)
	{
		const auto slot = fifo.write(1);
		slot.forEach([&](int index) { keys[static_cast<std::size_t>(index)] = {note, velocity, module, touch, juce::Time::getMillisecondCounter()}; });
	}

	void ScreenKeys::drain(juce::MidiBuffer &midi, Engine &engine)
	{
		const auto ready = fifo.read(fifo.getNumReady());
		const auto now = juce::Time::getMillisecondCounter();
		ready.forEach([&](int index)
		{
			const auto &key = keys[static_cast<std::size_t>(index)];
			if (key.velocity > 0.0f && now - key.at > FRESH)
				return;
			if (key.module != EVERYONE)
			{
				if (key.velocity > 0.0f)
					engine.ask(key.module, key.note, key.velocity, key.touch);
				else
					engine.leave(key.module, key.note);
				return;
			}
			midi.addEvent(key.velocity > 0.0f ? juce::MidiMessage::noteOn(1, key.note, key.velocity) : juce::MidiMessage::noteOff(1, key.note), 0);
		});
	}
}
