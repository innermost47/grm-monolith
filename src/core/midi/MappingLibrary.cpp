// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MappingLibrary.h"

namespace instrument
{
	namespace
	{
		constexpr const char *TAG = "MIDI_LEARN", *DEVICE = "device", *CATEGORY = "category";
		juce::String written(const juce::XmlElement &xml) { return xml.toString(juce::XmlElement::TextFormat().singleLine().withoutHeader()); }
	}

	MappingLibrary::MappingLibrary(juce::File folder, Preferences &preferences, PresetLibrary::Removal removal) : library(std::move(folder), removal), kept(preferences) {}

	// A device has another identifier on another computer: its name tells it.
	MappingProfile MappingLibrary::profile(const juce::String &name, const juce::XmlElement &xml)
	{
		juce::XmlElement whole(xml);
		whole.removeAttribute(CATEGORY);
		juce::XmlElement alike(whole);
		for (auto *one : alike.getChildIterator())
			one->removeAttribute(DEVICE);
		return {name.toStdString(), name.toStdString(), {}, written(whole).toStdString(), written(alike).toStdString()};
	}

	MappingProfile MappingLibrary::capture(const MidiLearnManager &learn) { return profile({}, *learn.toXml()); }

	void MappingLibrary::apply(MidiLearnManager &learn, const MappingProfile &mapping)
	{
		if (const auto xml = juce::parseXML(juce::String::fromUTF8(mapping.content.c_str())))
			learn.fromXml(*xml);
	}

	bool MappingLibrary::save(const juce::String &name, const MappingProfile &mapping) const
	{
		const auto xml = juce::parseXML(juce::String::fromUTF8(mapping.content.c_str()));
		return xml != nullptr && library.write(name, *xml);
	}

	std::optional<MappingProfile> MappingLibrary::read(const juce::String &name) const
	{
		const auto file = library.read(name);
		if (file == nullptr || !file->hasTagName(TAG))
			return std::nullopt;
		return profile(PresetLibrary::legalName(name), *file);
	}

	std::unique_ptr<juce::XmlElement> MappingLibrary::ofNewProject() const
	{
		if (const auto name = kept.firstMapping(); name.isNotEmpty())
			if (const auto mapping = read(name))
				return juce::parseXML(juce::String::fromUTF8(mapping->content.c_str()));
		return std::make_unique<juce::XmlElement>(TAG);
	}
}
