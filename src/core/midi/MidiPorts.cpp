// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MidiPorts.h"

namespace instrument
{
	namespace
	{
		struct Port
		{
			std::unique_ptr<juce::MidiOutput> output;
			juce::CriticalSection sending;
		};
	}

	MidiPorts::Send MidiPorts::open(const juce::String &id)
	{
		static std::map<juce::String, std::weak_ptr<Port>> opened;
		auto port = opened[id].lock();
		if (port == nullptr)
		{
			auto output = juce::MidiOutput::openDevice(id);
			if (output == nullptr)
				return {};
			port = std::make_shared<Port>();
			port->output = std::move(output);
			opened[id] = port;
		}
		return [port](const juce::MidiMessage &message)
		{
			const juce::ScopedLock guard(port->sending);
			port->output->sendMessageNow(message);
		};
	}
}
