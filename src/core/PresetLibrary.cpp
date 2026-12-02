// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PresetLibrary.h"

namespace instrument
{
	PresetLibrary::PresetLibrary(juce::File presetFolder) : folder(std::move(presetFolder)) {}

	juce::File PresetLibrary::defaultFolder()
	{
		return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("GRM Monolith").getChildFile("Presets");
	}

	juce::StringArray PresetLibrary::names() const
	{
		juce::StringArray list;
		for (const auto &file : folder.findChildFiles(juce::File::findFiles, false, juce::String("*") + FILE_EXTENSION))
			list.add(file.getFileNameWithoutExtension());
		list.sort(true);
		return list;
	}

	bool PresetLibrary::write(const juce::String &name, const juce::XmlElement &state) const
	{
		const auto clean = juce::File::createLegalFileName(name.trim());
		if (clean.isEmpty() || !folder.createDirectory())
			return false;
		return state.writeTo(folder.getChildFile(clean + FILE_EXTENSION));
	}

	std::unique_ptr<juce::XmlElement> PresetLibrary::read(const juce::String &name) const
	{
		const auto file = folder.getChildFile(juce::File::createLegalFileName(name.trim()) + FILE_EXTENSION);
		return file.existsAsFile() ? juce::XmlDocument::parse(file) : nullptr;
	}
}
