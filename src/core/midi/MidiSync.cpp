// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MidiSync.h"

namespace instrument
{
	namespace
	{
		constexpr auto PORTS = "clockOutputs", COMMANDS = "clockTransport";

		MidiSync::Send connect(const juce::String &id)
		{
			std::shared_ptr<juce::MidiOutput> port = juce::MidiOutput::openDevice(id);
			if (!port)
				return {};
			return [port](const auto &message) { port->sendMessageNow(message); };
		}
	}

	MidiSync::MidiSync(juce::PropertySet &settings, Open open)
		: prefs(settings), openPort(open ? open : connect), commands(prefs.getBoolValue(COMMANDS, true))
	{
		if (auto saved = prefs.getXmlValue(PORTS))
			for (auto *port : saved->getChildIterator())
				wanted.addIfNotAlreadyThere({port->getStringAttribute("id"), port->getStringAttribute("name")});
		if (!open)
		{
			plugged = juce::MidiDeviceListConnection::make([this] { scan(); });
			scan();
		}
	}

	MidiSync::~MidiSync()
	{
		stopTimer();
		while (!outputs.empty())
			close(outputs.begin()->first);
	}

	void MidiSync::scan()
	{
		juce::Array<MidiDevice> devices;
		for (const auto &device : juce::MidiOutput::getAvailableDevices())
			devices.add({device.identifier, device.name});
		update(std::move(devices));
	}

	void MidiSync::close(const juce::String &id)
	{
		const juce::ScopedLock guard(lock);
		auto &[send, started] = outputs.at(id);
		MidiClock::deliver({}, commands, started, send);
		outputs.erase(id);
	}

	void MidiSync::update(juce::Array<MidiDevice> devices)
	{
		found = std::move(devices);
		for (auto it = outputs.begin(); it != outputs.end();)
		{
			const MidiDevice device{(it++)->first, {}};
			if (!found.contains(device) || !selected(device))
				close(device.id);
		}
		for (const auto &device : found)
			if (selected(device) && !connected(device))
				if (auto send = openPort(device.id))
				{
					const juce::ScopedLock guard(lock);
					outputs.try_emplace(device.id, std::move(send), false);
				}
		if (outputs.empty())
		{
			enabled.store(false);
			stopTimer();
			fifo.finishedRead(fifo.getNumReady());
		}
		else if (!isTimerRunning())
		{
			startTimer(1); // dedicated MIDI dispatch, independent of the UI frame rate
			enabled.store(isTimerRunning());
			if (!enabled.load())
				while (!outputs.empty())
					close(outputs.begin()->first);
		}
		if (changed)
			changed();
	}

	void MidiSync::select(const MidiDevice &device)
	{
		if (selected(device))
			wanted.removeFirstMatchingValue(device);
		else
			wanted.add(device);
		juce::XmlElement saved("Outputs");
		for (const auto &port : wanted)
		{
			auto *child = saved.createNewChildElement("Output");
			child->setAttribute("id", port.id);
			child->setAttribute("name", port.name);
		}
		prefs.setValue(PORTS, &saved);
		update(found);
	}

	void MidiSync::transport(bool on)
	{
		{
			const juce::ScopedLock guard(lock);
			commands = on;
			if (!on)
				for (auto &[id, port] : outputs)
					MidiClock::deliver({}, false, port.second, port.first);
		}
		prefs.setValue(COMMANDS, on);
	}

	void MidiSync::push(MidiPulse pulse)
	{
		const auto slot = fifo.write(1);
		if (slot.blockSize1)
			queue[static_cast<std::size_t>(slot.startIndex1)] = pulse;
	}

	void MidiSync::render(const TransportState &state, double rate, int start, int end, double time)
	{
		if (enabled.load())
			clock.render(state, rate, start, end, time, [this](MidiPulse pulse) { push(pulse); });
		else
			clock = {};
	}

	void MidiSync::stop()
	{
		render({}, 0.0, 0, 0, juce::Time::getMillisecondCounterHiRes());
	}

	void MidiSync::hiResTimerCallback()
	{
		const auto now = juce::Time::getMillisecondCounterHiRes();
		while (fifo.getNumReady() > 0)
		{
			int start, size, other, rest;
			fifo.prepareToRead(1, start, size, other, rest);
			if (size == 0)
				break;
			const auto pulse = queue[static_cast<std::size_t>(start)];
			if (pulse.milliseconds > now)
				break;
			fifo.finishedRead(1);
			const juce::ScopedLock guard(lock);
			for (auto &[id, port] : outputs)
				MidiClock::deliver(pulse, commands, port.second, port.first);
		}
	}
}
