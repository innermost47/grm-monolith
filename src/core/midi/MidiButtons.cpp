// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MidiButtons.h"
#include <algorithm>
#include <string>
#include <utility>
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/Tuning.h"

namespace instrument
{
	namespace
	{
		constexpr int CHANNEL_AT = 7, SOURCE_AT = 11, CONTROL = 1 << 16; // the number is under them
		constexpr int SOURCE_MASK = 0x1f;
		static_assert(MidiRoutes::SOURCES <= 32);
		constexpr int PRESSED = 64, FULL = 127; // values of a controller
		constexpr const char *TAG = "BUTTON", *ID = "id", *NOTE = "note", *CC = "cc", *CHANNEL = "channel", *DEVICE = "device", *DEVICE_NAME = "name", *TRIGGER = "trigger";
	}

	MidiButtons::MidiButtons(MidiRoutes &itsRoutes) : routes(itsRoutes) { clear(); }

	bool MidiButtons::isControl(int link) { return (link & CONTROL) != 0; }
	int MidiButtons::numberOf(int link) { return link & 0x7f; }
	int MidiButtons::channelOf(int link) { return (link >> CHANNEL_AT & 0xf) + 1; }
	int MidiButtons::sourceOf(int link) { return link >> SOURCE_AT & SOURCE_MASK; }
	int MidiButtons::withoutSource(int link) { return link & ~(SOURCE_MASK << SOURCE_AT); }

	int MidiButtons::withSource(int link, int source) { return withoutSource(link) | source << SOURCE_AT; }

	int MidiButtons::packed(int source, const juce::MidiMessage &message)
	{
		const int number = message.isController() ? message.getControllerNumber() | CONTROL : message.getNoteNumber();
		return number | (message.getChannel() - 1) << CHANNEL_AT | source << SOURCE_AT;
	}

	// A DAW does not say which controller speaks: there, and for what was linked there, the channel alone tells them apart.
	bool MidiButtons::same(int link, int heard) const
	{
		constexpr int WHAT = CONTROL | ((1 << SOURCE_AT) - 1);
		if (link < 0 || (link & WHAT) != (heard & WHAT))
			return false;
		const int saved = sourceOf(link), from = sourceOf(heard);
		return saved == MidiRoutes::HOST || from == MidiRoutes::HOST || (saved < MidiRoutes::SOURCES && routes.liveSource(saved) == from);
	}

	bool MidiButtons::take(int source, const juce::MidiMessage &message, midibutton::Presses &presses, bool learningParameter)
	{
		const bool control = message.isController();
		if (source == MidiRoutes::WINDOW || (!control && !message.isNoteOnOrOff()))
			return false;
		const int heard = packed(source, message), value = control ? message.getControllerValue() : message.isNoteOn() ? FULL : 0;
		int request = learning.load();
		if (request >= 0 && value > 0 && learning.compare_exchange_strong(request, midibutton::NONE))
		{
			const int wanted = request % midibutton::COUNT;
			setTriggers(wanted, request >= midibutton::COUNT);
			bool already = false; // in a DAW, one that was linked elsewhere may be the same
			for (int i = 0; i < MidiLinks::ROOM && !already; ++i)
				already = links.at(i).target == wanted && same(links.at(i).control, heard);
			if (!already)
				links.add({wanted, heard});
			for (int i = 0; i < MidiLinks::ROOM; ++i)
				if (const auto link = links.at(i); link.target == wanted && same(link.control, heard))
					at(last, i) = {link, value};
			return true;
		}
		bool taken = false;
		std::array<bool, midibutton::COUNT> told{}; // one message, one press, were it linked twice
		for (int i = 0; i < MidiLinks::ROOM; ++i)
		{
			const auto link = links.at(i);
			if (!same(link.control, heard) || link.target >= midibutton::COUNT)
				continue;
			const int b = link.target, before = at(last, i).link == link ? at(last, i).value : 0;
			at(last, i) = {link, value};
			const bool down = value >= PRESSED, was = before >= PRESSED;
			// Some pads never say that they are let go: each stroke counts. A knob that goes through is one press.
			const bool again = down && (!control || (before == FULL && value == FULL));
			taken = true;
			if (learningParameter || at(told, b) || !(down != was || again) || (!down && isHeld(b, i)))
				continue;
			at(told, b) = true;
			at(presses.events, presses.count++) = {b, down};
			if (down)
				at(pressesSeen, b).fetch_add(1, std::memory_order_relaxed);
		}
		return taken;
	}

	bool MidiButtons::isHeld(int button, int besides) const
	{
		for (int i = 0; i < MidiLinks::ROOM; ++i)
			if (const auto &left = at(last, i); i != besides && left.link.target == button && left.value >= PRESSED && left.link == links.at(i))
				return true;
		return false;
	}

	int MidiButtons::count() const
	{
		int linked = 0;
		for (int b = 0; b < midibutton::COUNT; ++b)
			linked += isLinked(b);
		return linked;
	}

	void MidiButtons::clear()
	{
		cancel();
		links.clear();
		for (int b = 0; b < midibutton::COUNT; ++b)
			setTriggers(b, midibutton::isDice(b));
	}

	juce::String MidiButtons::padOf(int button) const
	{
		juce::StringArray pads;
		for (const int control : controlsOf(button))
			pads.add(describe(control, true));
		return pads.joinIntoString(" and ");
	}

	juce::String MidiButtons::describe(int link, bool detailed) const
	{
		if (link < 0)
			return {};
		juce::String said = (link & CONTROL) != 0 ? "CC " + juce::String(numberOf(link)) : juce::String(Tuning::noteName(numberOf(link)));
		if (!detailed)
			return said;
		said << ", channel " << channelOf(link);
		if (const auto *device = routes.deviceOf(sourceOf(link)))
			said << ", " << device->name;
		return said;
	}

	juce::String MidiButtons::idOf(int button)
	{
		using namespace midibutton;
		const auto track = [button](int first, const char *what) { return juce::String(ParameterRegistry::modulePrefix(button - first)) + what; };
		if (button >= Slot)
			return "scene_" + juce::String(button - Slot + 1);
		if (button >= Bank)
			return "bank_" + juce::String(button - Bank + 1);
		if (button >= Join)
			return track(Join, "dice_joins");
		if (button >= Arm)
			return track(Arm, "arm");
		if (button >= Dice)
			return track(Dice, "dice");
		if (button >= Launch)
			return track(Launch, "launch");
		return button == Play ? "play" : button == Record ? "record" : "dice";
	}

	juce::String MidiButtons::nameOf(int button)
	{
		using namespace midibutton;
		const auto track = [button](int first, const char *what) { return juce::String(MODULE_NAMES[button - first]) + what; };
		if (button >= Slot)
			return "Scene " + juce::String(button - Slot + 1) + " of the page";
		if (button >= Bank)
			return "Page " + juce::String::charToString(static_cast<juce::juce_wchar>('A' + button - Bank));
		if (button >= Join)
			return track(Join, ", follows the dice of the sequencer");
		if (button >= Arm)
			return track(Arm, ", armed to record");
		if (button >= Dice)
			return track(Dice, ", random notes");
		if (button >= Launch)
			return track(Launch, ", play and stop");
		return button == Play ? "Play and stop" : button == Record ? "Record" : "Random notes on every track";
	}

	MidiButtons::Links MidiButtons::all() const
	{
		Links now;
		now.pads = links.all();
		for (int b = 0; b < midibutton::COUNT; ++b)
			at(now.triggers, b) = triggers(b);
		return now;
	}

	void MidiButtons::set(const Links &wanted)
	{
		cancel();
		links.set(wanted.pads);
		for (int b = 0; b < midibutton::COUNT; ++b)
			setTriggers(b, at(wanted.triggers, b));
	}

	void MidiButtons::write(juce::XmlElement &parent) const
	{
		for (int b = 0; b < midibutton::COUNT; ++b)
		{
			auto controls = controlsOf(b);
			if (controls.empty() && triggers(b) == midibutton::isDice(b))
				continue;
			if (controls.empty())
				controls.push_back(NOTHING);
			for (const int link : controls) // one element for each: an older version reads the last
			{
				auto *xml = parent.createNewChildElement(TAG);
				xml->setAttribute(ID, idOf(b));
				xml->setAttribute(TRIGGER, triggers(b) ? 1 : 0);
				if (link >= 0)
					writeLink(*xml, link);
			}
		}
	}

	void MidiButtons::writeLink(juce::XmlElement &xml, int link) const
	{
		xml.setAttribute((link & CONTROL) != 0 ? CC : NOTE, numberOf(link));
		xml.setAttribute(CHANNEL, channelOf(link));
		if (const auto *device = routes.deviceOf(sourceOf(link)))
		{
			xml.setAttribute(DEVICE, device->id);
			xml.setAttribute(DEVICE_NAME, device->name);
		}
	}

	void MidiButtons::read(const juce::XmlElement &parent)
	{
		for (const auto *xml : parent.getChildWithTagNameIterator(TAG))
			for (int b = 0; b < midibutton::COUNT; ++b)
			{
				if (xml->getStringAttribute(ID) != idOf(b))
					continue;
				setTriggers(b, xml->getBoolAttribute(TRIGGER, midibutton::isDice(b)));
				links.add({b, readLink(*xml)});
			}
	}

	int MidiButtons::readLink(const juce::XmlElement &xml) const
	{
		const bool control = xml.hasAttribute(CC);
		const int number = xml.getIntAttribute(control ? CC : NOTE, -1), channel = xml.getIntAttribute(CHANNEL, 1);
		if (number < 0 || number > 127 || channel < 1 || channel > midiroute::CHANNELS)
			return NOTHING;
		const auto device = xml.getStringAttribute(DEVICE);
		const int source = device.isEmpty() ? static_cast<int>(MidiRoutes::HOST) : routes.sourceOf({device, xml.getStringAttribute(DEVICE_NAME, device)});
		return number | (control ? CONTROL : 0) | (channel - 1) << CHANNEL_AT | source << SOURCE_AT;
	}
}
