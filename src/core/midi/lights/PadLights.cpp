// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/lights/PadLights.h"
#include "core/midi/MidiButtons.h"
#include "core/midi/lights/PadLampLibrary.h"
#include "core/midi/lights/PadMessage.h"

namespace instrument
{
	namespace
	{
		constexpr double BLINK = 250.0, AFTER_A_STROKE = 40.0, SHOWN = 1200.0; // ms
		constexpr int PATIENCE = 500;										  // ms, for a controller that does not answer as the application closes
		constexpr auto KEPT = "padLights", TAG = "Controller", NAME = "name";

		// Windows gives the two ends of one port two names.
		juce::String ofOutput(const juce::String &name) { return name.replace("MIDIIN", "MIDIOUT"); }
	}

	PadLights::PadLights(juce::PropertySet &settings, const MidiRoutes &itsRoutes, MidiPorts::Open open) : prefs(settings), routes(itsRoutes), openPort(open ? open : MidiPorts::open)
	{
		if (const auto saved = prefs.getXmlValue(KEPT))
			for (const auto *one : saved->getChildIterator())
				lamps[one->getStringAttribute(NAME)] = PadLampLibrary::read(*one);
		if (!open)
		{
			plugged = juce::MidiDeviceListConnection::make([this] { scan(); });
			scan();
		}
	}

	PadLights::~PadLights()
	{
		for (const auto &[pad, now] : std::exchange(told, {}))
			if (now.value != 0)
				tell(pad, now.name, 0);
		settle();
	}

	void PadLights::settle()
	{
		for (int waited = 0; sender.getNumJobs() > 0 && waited < PATIENCE; ++waited)
			juce::Thread::sleep(1);
	}

	void PadLights::scan()
	{
		juce::Array<MidiDevice> outputs;
		for (const auto &one : juce::MidiOutput::getAvailableDevices())
			outputs.add({one.identifier, one.name});
		update(std::move(outputs));
	}

	void PadLights::update(juce::Array<MidiDevice> outputs)
	{
		found = std::move(outputs);
		for (auto it = ports.begin(); it != ports.end();)
			it = it->second == nullptr || !found.contains(MidiDevice{it->first, {}}) ? // one that refused is asked again
				 ports.erase(it) : std::next(it);
		for (auto it = told.begin(); it != told.end();) // one that comes back knows nothing any more
			it = ports.count(it->first.output) == 0 ? told.erase(it) : std::next(it);
	}

	const MidiDevice *PadLights::outputOf(const juce::String &name) const
	{
		const MidiDevice *only = nullptr;
		for (const auto &one : found)
			if (one.name == name || one.name == ofOutput(name))
			{
				if (only != nullptr)
					return nullptr;
				only = &one;
			}
		return only;
	}

	PadLamp PadLights::lampOf(const juce::String &name) const
	{
		const auto it = lamps.find(name);
		return it != lamps.end() ? it->second : PadLampLibrary::usual(name);
	}

	void PadLights::putOut(const juce::String &name)
	{
		for (auto it = told.begin(); it != told.end();)
		{
			if (it->second.name != name)
			{
				++it;
				continue;
			}
			if (it->second.value != 0)
				tell(it->first, name, 0);
			it = told.erase(it);
		}
	}

	void PadLights::setLamp(const juce::String &name, const PadLamp &lamp)
	{
		putOut(name); // in the words it knew
		lamps[name] = lamp;
		juce::XmlElement saved("PadLights");
		for (const auto &[device, kept] : lamps)
			if (kept != PadLampLibrary::usual(device))
			{
				auto *one = saved.createNewChildElement(TAG);
				one->setAttribute(NAME, device);
				PadLampLibrary::write(*one, kept);
			}
		prefs.setValue(KEPT, &saved);
		shown[name] = -1.0; // from the next refresh on
	}

	MidiPorts::Send &PadLights::portOf(const juce::String &output)
	{
		const auto port = ports.find(output);
		return port != ports.end() ? port->second : ports.emplace(output, openPort(output)).first->second;
	}

	bool PadLights::isOpen(const juce::String &name) const
	{
		const auto *output = outputOf(name);
		const auto port = output != nullptr ? ports.find(output->id) : ports.end();
		return port == ports.end() || port->second != nullptr; // one that nobody needed yet may be
	}

	void PadLights::tell(const Pad &pad, const juce::String &name, int value)
	{
		const auto &send = portOf(pad.output);
		const auto lamp = lampOf(name);
		const int number = MidiButtons::numberOf(pad.link);
		const auto message = PadMessage::of(value == 0 && !lamp.darkens.empty() ? lamp.darkens : lamp.lights, {MidiButtons::isControl(pad.link), MidiButtons::channelOf(pad.link), number, number - lamp.first}, value);
		if (send != nullptr && message)
			sender.addJob([send, said = *message] { send(said); });
	}

	void PadLights::advance(const std::vector<PadWish> &wishes, unsigned touches, double now)
	{
		const bool blinks = std::fmod(now, 2.0 * BLINK) < BLINK;
		for (auto &[name, until] : shown)
			if (until < 0.0)
				until = now + SHOWN;
		std::map<Pad, Told> wanted;
		for (const auto &wish : wishes)
		{
			const auto *device = routes.deviceOf(routes.liveSource(MidiButtons::sourceOf(wish.link)));
			const auto *output = device != nullptr ? outputOf(device->name) : nullptr;
			if (output == nullptr)
				continue;
			const auto lamp = lampOf(device->name);
			if (lamp.lights.empty())
				continue;
			const auto showing = shown.find(device->name);
			const bool lit = wish.light == PadLight::On || (wish.light == PadLight::Waiting && blinks) || (showing != shown.end() && now < showing->second);
			auto &one = wanted[{output->id, MidiButtons::withoutSource(wish.link)}];
			one.name = device->name;
			if (lit && one.value == 0) // for two buttons, it is on while one of them is
				one.value = lamp.values[static_cast<std::size_t>(wish.module >= 0 && wish.module < NUM_MODULES ? wish.module : PadLamp::OTHERS)];
		}
		if (std::exchange(seen, touches) != touches)
			again = now + AFTER_A_STROKE;
		const bool all = again && now >= *again;
		if (all)
			again.reset();
		for (auto it = told.begin(); it != told.end();)
		{
			if (wanted.count(it->first) != 0)
			{
				++it;
				continue;
			}
			if (it->second.value != 0)
				tell(it->first, it->second.name, 0);
			it = told.erase(it);
		}
		for (const auto &[pad, one] : wanted)
			if (const auto before = told.find(pad); all || before == told.end() || before->second.value != one.value)
			{
				tell(pad, one.name, one.value);
				told[pad] = one;
			}
	}
}
