// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MidiLearnManager.h"
#include <algorithm>
#include <tuple>
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		constexpr int NOTE_BASE = 128; // Under it, the number of a CC of any channel and any device; from it on, what MidiButtons packs.
		constexpr bool isPacked(int link) { return link >= NOTE_BASE; }
		constexpr const char *LOW = "low", *HIGH = "high", *REVERSED = "reversed";
	}

	MidiLearnManager::MidiLearnManager(juce::AudioProcessorValueTreeState &apvts, MidiRoutes &routes)
		: pads(routes)
	{
		parameters.reserve(ParameterRegistry::definitions().size());
		for (const auto &def : ParameterRegistry::definitions())
			parameters.push_back(apvts.getParameter(def.id));
	}

	int MidiLearnManager::packedOf(int link) { return isPacked(link) ? link - NOTE_BASE : -1; }
	int MidiLearnManager::controlOf(int packed) { return packed + NOTE_BASE; }

	std::vector<MappingLink> MidiLearnManager::table() const
	{
		std::vector<MappingLink> all;
		for (const auto &link : pads.all().pads)
			all.push_back({MappingTarget::button(link.target), controlOf(link.control)});
		for (const auto &link : links.all())
			all.push_back({MappingTarget::knob(link.target), link.control, link.low, link.high, link.reversed});
		const auto place = [](const MappingLink &link)
		{
			const int packed = packedOf(link.control);
			return packed < 0 ? std::tuple{-1, 0, 0, link.control} : std::tuple{MidiButtons::sourceOf(packed), MidiButtons::channelOf(packed), MidiButtons::isControl(packed) ? 0 : 1, MidiButtons::numberOf(packed)};
		};
		std::stable_sort(all.begin(), all.end(), [&](const auto &a, const auto &b) { return place(a) < place(b); });
		return all;
	}

	void MidiLearnManager::learn(const MappingTarget &target)
	{
		if (target.isKnob())
			startLearn(target.index);
		else if (target.isSet())
			learnButton(target.index);
	}

	bool MidiLearnManager::isLearning(const MappingTarget &target) const
	{
		return target.isSet() && (target.isKnob() ? learningParamIndex.load() : pads.learned()) == target.index;
	}

	void MidiLearnManager::forget(const MappingTarget &target, int control)
	{
		if (target.isKnob())
			clearMapping(target.index, control);
		else if (target.isSet())
			pads.forget(target.index, packedOf(control));
	}

	void MidiLearnManager::setRange(const MappingLink &link)
	{
		if (link.target.isKnob())
			links.setRange({link.target.index, link.control, juce::jmin(link.low, link.high), juce::jmax(link.low, link.high), link.reversed});
	}

	void MidiLearnManager::rebind(int from, int to)
	{
		links.rebind(from, to);
		if (isPacked(from) && isPacked(to))
			pads.rebind(packedOf(from), packedOf(to));
	}

	MidiLearnManager::Heard MidiLearnManager::heard() const
	{
		const auto now = last.load(std::memory_order_relaxed);
		const auto times = static_cast<unsigned>(now >> 32);
		return {times == 0 ? -1 : static_cast<int>(now & 0xffffffffu), times};
	}

	bool MidiLearnManager::matches(int link, int heard) const
	{
		return isPacked(link) ? pads.same(link - NOTE_BASE, heard) : link >= 0 && MidiButtons::isControl(heard) && MidiButtons::numberOf(heard) == link;
	}

	bool MidiLearnManager::isLearned(const juce::MidiMessage &controller, int source) const
	{
		const int heard = MidiButtons::packed(source, controller);
		for (int i = 0; i < MidiLinks::ROOM; ++i)
			if (matches(links.at(i).control, heard))
				return true;
		return false;
	}

	int MidiLearnManager::linkedCount() const
	{
		int linked = 0;
		for (int i = 0; i < count(); ++i)
			linked += mapping(i) >= 0;
		return linked;
	}

	juce::String MidiLearnManager::label(int link, bool detailed) const
	{
		if (isPacked(link))
			return pads.describe(link - NOTE_BASE, detailed);
		return link >= 0 ? "CC " + juce::String(link) : juce::String();
	}

	int MidiLearnManager::getMappedCC(int paramIndex) const
	{
		for (const int link : mappingsOf(paramIndex))
			if (!isPacked(link) || MidiButtons::isControl(link - NOTE_BASE))
				return isPacked(link) ? MidiButtons::numberOf(link - NOTE_BASE) : link;
		return -1;
	}

	void MidiLearnManager::setMappedCC(int paramIndex, int cc)
	{
		clearMapping(paramIndex);
		if (isValidIndex(paramIndex) && cc < NOTE_BASE)
			links.add({paramIndex, cc});
	}

	void MidiLearnManager::clearAll()
	{
		links.clear();
		cancelLearn();
		pads.clear();
	}

	bool MidiLearnManager::take(int source, const juce::MidiMessage &msg, midibutton::Presses &presses)
	{
		const bool learning = isValidIndex(learningParamIndex.load()) && (msg.isController() || msg.isNoteOn());
		const bool button = pads.take(source, msg, presses, learning);
		// Ordinary CCs still reach parameters at their sample position in the controller path.
		if (!button && !msg.isNoteOnOrOff())
			return false;
		const bool mapped = processMidiMessage(msg, source);
		if (button)
			touched.fetch_add(1, std::memory_order_relaxed);
		return button || mapped;
	}

	bool MidiLearnManager::processMidiMessage(const juce::MidiMessage &msg, int source)
	{
		const bool control = msg.isController();
		if (!control && (!msg.isNoteOnOrOff() || source == MidiRoutes::WINDOW))
			return false;

		const int heard = MidiButtons::packed(source, msg);
		if (source != MidiRoutes::WINDOW && (control || msg.isNoteOn())) // the audio thread alone writes it
			last.store(((last.load(std::memory_order_relaxed) >> 32) + 1) << 32 | static_cast<std::uint32_t>(controlOf(heard)), std::memory_order_relaxed);
		if (control || msg.isNoteOn())
			if (const int wanted = learningParamIndex.exchange(-1); isValidIndex(wanted))
			{
				bool already = false;
				for (int i = 0; i < MidiLinks::ROOM && !already; ++i)
					already = links.at(i).target == wanted && matches(links.at(i).control, heard);
				if (!already)
					links.add({wanted, NOTE_BASE + heard});
			}

		const float value = control ? msg.getControllerValue() / static_cast<float>(NOTE_BASE - 1) : msg.isNoteOn() ? msg.getFloatVelocity() : 0.0f;
		bool matched = false;
		for (int i = 0; i < MidiLinks::ROOM; ++i)
		{
			const auto link = links.at(i);
			if (!matches(link.control, heard) || !isValidIndex(link.target))
				continue;
			if (auto *parameter = parameters[static_cast<std::size_t>(link.target)])
				parameter->setValueNotifyingHost(link.at(value));
			matched = true;
		}
		if (matched)
			touched.fetch_add(1, std::memory_order_relaxed);
		return matched;
	}

	std::unique_ptr<juce::XmlElement> MidiLearnManager::toXml() const
	{
		auto learnXml = std::make_unique<juce::XmlElement>("MIDI_LEARN");
		const auto &defs = ParameterRegistry::definitions();
		for (const auto &link : links.all())
		{
			auto *mapXml = learnXml->createNewChildElement("MAP");
			mapXml->setAttribute("id", defs[static_cast<std::size_t>(link.target)].id);
			if (isPacked(link.control))
				pads.writeLink(*mapXml, link.control - NOTE_BASE);
			else
				mapXml->setAttribute("cc", link.control);
			if (link.isWhole())
				continue;
			mapXml->setAttribute(LOW, static_cast<double>(link.low));
			mapXml->setAttribute(HIGH, static_cast<double>(link.high));
			mapXml->setAttribute(REVERSED, link.reversed);
		}
		pads.write(*learnXml);
		return learnXml;
	}

	void MidiLearnManager::fromXml(const juce::XmlElement &learnXml)
	{
		clearAll();
		pads.read(learnXml);
		const auto &defs = ParameterRegistry::definitions();
		for (auto *mapXml : learnXml.getChildIterator())
		{
			if (!mapXml->hasTagName("MAP"))
				continue;

			juce::String id = mapXml->getStringAttribute("id");
			const auto ranged = [mapXml](int index, int control)
			{
				const auto share = [mapXml](const char *name, double whole) { return static_cast<float>(juce::jlimit(0.0, 1.0, mapXml->getDoubleAttribute(name, whole))); };
				const float low = share(LOW, 0.0), high = share(HIGH, 1.0);
				return MidiLink{index, control, juce::jmin(low, high), juce::jmax(low, high), mapXml->getBoolAttribute(REVERSED)};
			};
			for (size_t i = 0; i < defs.size(); ++i)
			{
				if (defs[i].id == id)
				{
					const int index = static_cast<int>(i);
					if (mapXml->hasAttribute("cc") && !mapXml->hasAttribute("channel")) // of an older session
						links.add(ranged(index, juce::jlimit(-1, NOTE_BASE - 1, mapXml->getIntAttribute("cc", -1))));
					else if (const int packed = pads.readLink(*mapXml); packed >= 0)
						links.add(ranged(index, NOTE_BASE + packed));
					break;
				}
			}
		}
	}
}
