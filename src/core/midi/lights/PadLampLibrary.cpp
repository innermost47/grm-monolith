// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/lights/PadLampLibrary.h"

namespace instrument
{
	namespace
	{
		constexpr const char *FILE_TAG = "PAD_LIGHTS", *LIGHTS = "lights", *DARKENS = "darkens", *FIRST = "first", *VALUES = "values";

		// Arturia publishes no chart of the MiniLab mkII. Two of its users have read the same message: pad from 0 to 15, then the colour (1 red, 4 green,
		// 5 yellow, 16 blue, 17 magenta, 20 cyan, 127 white). forums.steinberg.net/t/774395, gist.github.com/twamp22/9d9ba9b508f6d56c6ad16546353188e6.
		PadLamp miniLab() { return {"F0 00 20 6B 7F 42 02 00 10 70+P V F7", {}, 36, {1, 20, 4, 17, 127}}; }
	}

	PadLampLibrary::PadLampLibrary(juce::File folder, PresetLibrary::Removal removal) : library(std::move(folder), removal) {}

	const std::vector<PadLampProfile> &PadLampLibrary::all()
	{
		static const std::vector<PadLampProfile> profiles{
			{"What the pad sends, sent back", "Sent back", "Any controller", PadLamp{}, {}},
			{"No light", "No light", "Any controller", PadLamp{{}, {}, PadLamp::FIRST, PadLamp{}.values}, {}},
			{"Arturia MiniLab mkII", "MiniLab mkII", "Known by name", miniLab(), "MiniLab mk"}};
		return profiles;
	}

	const PadLamp &PadLampLibrary::usual(const juce::String &device)
	{
		for (const auto &one : all())
			if (!one.device.empty() && device.containsIgnoreCase(juce::String(one.device)))
				return one.lamp;
		return all().front().lamp;
	}

	void PadLampLibrary::write(juce::XmlElement &xml, const PadLamp &lamp)
	{
		juce::StringArray values;
		for (const int value : lamp.values)
			values.add(juce::String(value));
		xml.setAttribute(LIGHTS, juce::String(lamp.lights));
		xml.setAttribute(DARKENS, juce::String(lamp.darkens));
		xml.setAttribute(FIRST, lamp.first);
		xml.setAttribute(VALUES, values.joinIntoString(" "));
	}

	PadLamp PadLampLibrary::read(const juce::XmlElement &xml)
	{
		PadLamp lamp;
		lamp.lights = xml.getStringAttribute(LIGHTS, juce::String(lamp.lights)).toStdString();
		lamp.darkens = xml.getStringAttribute(DARKENS).toStdString();
		lamp.first = juce::jlimit(0, 127, xml.getIntAttribute(FIRST, PadLamp::FIRST));
		const auto values = juce::StringArray::fromTokens(xml.getStringAttribute(VALUES), false);
		for (int i = 0; i < juce::jmin(values.size(), static_cast<int>(lamp.values.size())); ++i)
			lamp.values[static_cast<std::size_t>(i)] = juce::jlimit(0, 127, values[i].getIntValue());
		return lamp;
	}

	bool PadLampLibrary::save(const juce::String &name, const PadLampProfile &lamp) const
	{
		juce::XmlElement file(FILE_TAG);
		write(file, lamp.lamp);
		return library.write(name, file);
	}

	std::optional<PadLampProfile> PadLampLibrary::read(const juce::String &name) const
	{
		const auto file = library.read(name);
		if (file == nullptr || !file->hasTagName(FILE_TAG))
			return std::nullopt;
		const auto legal = PresetLibrary::legalName(name).toStdString();
		return PadLampProfile{legal, legal, {}, read(*file), {}};
	}
}
