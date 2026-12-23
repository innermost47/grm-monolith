// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/ControllerInputs.h"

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
		juce::Array<MidiDevice> found;
		for (const auto &one : juce::MidiInput::getAvailableDevices())
			found.add({one.identifier, one.name});
		return found;
	}

	void ControllerInputs::look()
	{
		for (const auto &device : plugged())
		{
			const int source = routes.sourceOf(device);
			const juce::ScopedLock lock(naming);
			if (source >= MidiRoutes::FIRST_DEVICE)
				ids.set(source - MidiRoutes::FIRST_DEVICE, device.id);
		}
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
		int index = -1;
		if (input != nullptr)
		{
			const juce::ScopedLock lock(naming);
			index = ids.indexOf(input->getIdentifier());
		}
		collectors[static_cast<std::size_t>(index < 0 ? MidiRoutes::HOST : MidiRoutes::FIRST_DEVICE + index)].addMessageToQueue(message);
	}
}
