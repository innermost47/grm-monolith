// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MidiRoutes.h"

namespace instrument
{
	namespace
	{
		constexpr const char *MODULE_TAG = "MODULE", *DEVICE_TAG = "CONTROLLER", *INDEX = "index", *ID = "id", *NAME = "name";
	}

	MidiRoutes::MidiRoutes(const Channels &choices) : channels(choices)
	{
		knownSources.fill(EVERY_SOURCE);
		for (int s = 0; s < SOURCES; ++s)
			live[static_cast<std::size_t>(s)].store(s);
		for (auto &from : sources)
			from.store(EVERY_SOURCE);
	}

	unsigned MidiRoutes::heard(int source, int channel) const
	{
		if (source == WINDOW)
			return EVERY_PLACE;
		unsigned modules = 0;
		for (std::size_t m = 0; m < channels.size(); ++m)
		{
			const int wanted = channelOf(m);
			const bool same = wanted == midiroute::EVERY_CHANNEL || wanted == channel;
			// The host is not a controller: nothing chosen among them silences it.
			const bool from = source == HOST || (sources[m].load(std::memory_order_relaxed) >> source & 1u) != 0;
			modules |= same && from ? 1u << m : 0u;
		}
		return modules;
	}

	unsigned MidiRoutes::press(int source, int channel, int note)
	{
		const auto modules = heard(source, channel);
		auto &key = held[static_cast<std::size_t>(source)][static_cast<std::size_t>(channel - 1)][static_cast<std::size_t>(note)];
		key = static_cast<std::uint8_t>(key | modules);
		if (source != WINDOW)
			last.store((source << 16) | (channel << 8) | note, std::memory_order_relaxed);
		return modules;
	}

	unsigned MidiRoutes::lift(int source, int channel, int note)
	{
		// A key that was pressed before anything was watched is let go everywhere.
		const auto modules = std::exchange(held[static_cast<std::size_t>(source)][static_cast<std::size_t>(channel - 1)][static_cast<std::size_t>(note)], std::uint8_t{0});
		return modules != 0 ? modules : heard(source, channel);
	}

	unsigned MidiRoutes::changed()
	{
		unsigned modules = 0;
		for (std::size_t m = 0; m < channels.size(); ++m)
		{
			const int channel = channelOf(m);
			const auto from = sources[m].load(std::memory_order_relaxed);
			const bool other = std::exchange(knownChannels[m], channel) != channel;
			if ((std::exchange(knownSources[m], from) != from) || other)
				modules |= 1u << m;
		}
		return modules;
	}

	void MidiRoutes::forget() { held = {}; }

	MidiRoutes::Key MidiRoutes::lastKey() const
	{
		const int key = last.load(std::memory_order_relaxed);
		return key < 0 ? Key{} : Key{key >> 16, key >> 8 & 0xff, key & 0xff};
	}

	int MidiRoutes::sourceOf(const MidiDevice &device)
	{
		int index = known.indexOf(device);
		if (index < 0)
		{
			if (known.size() >= midiroute::MOST_DEVICES)
				return HOST;
			index = known.size();
			known.add(device);
			refresh();
		}
		return FIRST_DEVICE + index;
	}

	void MidiRoutes::connected(const juce::Array<MidiDevice> &devices)
	{
		present = devices;
		for (const auto &device : present)
			sourceOf(device);
		refresh();
	}

	// A USB port change may give the controller a new identifier. Never guess between namesakes.
	int MidiRoutes::match(const MidiDevice &device) const
	{
		const int exact = known.indexOf(device);
		if (device.name.isEmpty() || present.contains(device))
			return exact;
		const MidiDevice *only = nullptr;
		for (const auto &candidate : present)
			if (candidate.name == device.name)
			{
				if (only)
					return exact;
				only = &candidate;
			}
		return only ? known.indexOf(*only) : exact;
	}

	void MidiRoutes::choose(int module, juce::Array<MidiDevice> devices)
	{
		chosen[static_cast<std::size_t>(module)] = std::move(devices);
		refresh();
	}

	const MidiDevice *MidiRoutes::deviceOf(int source) const
	{
		const int index = source - FIRST_DEVICE;
		return juce::isPositiveAndBelow(index, known.size()) ? &known.getReference(index) : nullptr;
	}

	juce::String MidiRoutes::nameOf(int source) const
	{
		return source == HOST ? juce::String("The DAW") : known[source - FIRST_DEVICE].name;
	}

	void MidiRoutes::refresh()
	{
		++versions;
		for (int i = 0; i < known.size(); ++i)
		{
			const int index = match(known.getReference(i));
			live[static_cast<std::size_t>(FIRST_DEVICE + i)].store(FIRST_DEVICE + (index < 0 ? i : index), std::memory_order_relaxed);
		}
		for (std::size_t m = 0; m < chosen.size(); ++m)
		{
			std::uint32_t from = chosen[m].isEmpty() ? EVERY_SOURCE : 0u;
			for (const auto &device : chosen[m])
				if (const int index = match(device); index >= 0)
					from |= 1u << (FIRST_DEVICE + index);
			sources[m].store(from, std::memory_order_relaxed);
		}
	}

	std::unique_ptr<juce::XmlElement> MidiRoutes::toXml() const
	{
		auto xml = std::make_unique<juce::XmlElement>(midiroute::SESSION_TAG);
		for (std::size_t m = 0; m < chosen.size(); ++m)
		{
			if (chosen[m].isEmpty())
				continue;
			auto *module = xml->createNewChildElement(MODULE_TAG);
			module->setAttribute(INDEX, static_cast<int>(m));
			for (const auto &device : chosen[m])
			{
				auto *one = module->createNewChildElement(DEVICE_TAG);
				one->setAttribute(ID, device.id);
				one->setAttribute(NAME, device.name);
			}
		}
		return xml;
	}

	void MidiRoutes::fromXml(const juce::XmlElement *xml)
	{
		for (auto &devices : chosen)
			devices.clear();
		if (xml != nullptr)
			for (const auto *module : xml->getChildWithTagNameIterator(MODULE_TAG))
				if (const int m = module->getIntAttribute(INDEX, -1); m >= 0 && m < place::PLAYED)
					for (const auto *device : module->getChildWithTagNameIterator(DEVICE_TAG))
						if (const auto id = device->getStringAttribute(ID); id.isNotEmpty())
							chosen[static_cast<std::size_t>(m)].addIfNotAlreadyThere({id, device->getStringAttribute(NAME, id)});
		refresh();
	}
}
