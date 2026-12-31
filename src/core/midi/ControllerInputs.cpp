// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/ControllerInputs.h"
#include <algorithm>
#include "core/midi/ComputerKeys.h"

namespace instrument
{
	namespace { constexpr double UNTIL_PREPARED = 48000.0; } // Hz

	ControllerInputs::ControllerInputs(juce::AudioDeviceManager &itsDevices, MidiRoutes &itsRoutes) : devices(itsDevices), routes(itsRoutes)
	{
		prepare(UNTIL_PREPARED);
		look();
		watching = juce::MidiDeviceListConnection::make([this] { look(); });
		devices.addMidiInputDeviceCallback({}, this);
	}

	ControllerInputs::~ControllerInputs() { devices.removeMidiInputDeviceCallback({}, this); }

	juce::Array<MidiDevice> ControllerInputs::plugged()
	{
		juce::Array<MidiDevice> found{ComputerKeys::device()}; // it is always there
		for (const auto &one : juce::MidiInput::getAvailableDevices())
			found.add({one.identifier, one.name});
		return found;
	}

	void ControllerInputs::look() { update(plugged()); }

	void ControllerInputs::update(const juce::Array<MidiDevice> &connected)
	{
		routes.connected(connected);
		decltype(ids) next{};
		for (const auto &device : connected)
		{
			const int source = routes.sourceOf(device);
			if (source >= MidiRoutes::FIRST_DEVICE)
				next[static_cast<std::size_t>(source - MidiRoutes::FIRST_DEVICE)] = device.id;
		}
		const juce::ScopedLock lock(naming);
		ids.swap(next);
	}

	void ControllerInputs::prepare(double sampleRate)
	{
		for (auto &one : collectors)
			one.reset(sampleRate);
	}

	void ControllerInputs::collect(MidiMerge<MidiRoutes::SOURCES> &streams, int numSamples)
	{
		for (int s = 0; s < MidiRoutes::SOURCES; ++s)
			if (s != MidiRoutes::WINDOW)
				collectors[static_cast<std::size_t>(s)].removeNextBlockOfMessages(streams[s], numSamples);
	}

	void ControllerInputs::handleIncomingMidiMessage(juce::MidiInput *input, const juce::MidiMessage &message)
	{
		if (input != nullptr)
			receive(input->getIdentifier(), message);
	}

	void ControllerInputs::receive(const juce::String &identifier, const juce::MidiMessage &message)
	{
		int source = MidiRoutes::HOST;
		{
			const juce::ScopedLock lock(naming);
			const auto found = std::find(ids.begin(), ids.end(), identifier);
			if (found == ids.end() || identifier.isEmpty())
				return;
			source = MidiRoutes::FIRST_DEVICE + static_cast<int>(found - ids.begin());
		}
		collectors[static_cast<std::size_t>(source)].addMessageToQueue(message);
	}
}
