// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PresetLibrary.h"

namespace instrument
{
	PresetLibrary::PresetLibrary(juce::File presetFolder, Removal removalMode) : folder(std::move(presetFolder)), removal(removalMode) {}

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

	juce::String PresetLibrary::legalName(const juce::String &name)
	{
		return juce::File::createLegalFileName(name.trim());
	}

	juce::File PresetLibrary::fileOf(const juce::String &name) const
	{
		return folder.getChildFile(legalName(name) + FILE_EXTENSION);
	}

	bool PresetLibrary::write(const juce::String &name, const juce::XmlElement &state) const
	{
		if (legalName(name).isEmpty() || !folder.createDirectory())
			return false;
		return state.writeTo(fileOf(name));
	}

	std::unique_ptr<juce::XmlElement> PresetLibrary::read(const juce::String &name) const
	{
		const auto file = fileOf(name);
		return file.existsAsFile() ? juce::XmlDocument::parse(file) : nullptr;
	}

	bool PresetLibrary::exists(const juce::String &name) const
	{
		return legalName(name).isNotEmpty() && fileOf(name).existsAsFile();
	}

	bool PresetLibrary::rename(const juce::String &from, const juce::String &to) const
	{
		if (!exists(from) || legalName(to).isEmpty())
			return false;
		// A change of case only is a rename on its own (the file systems of Windows and macOS ignore case).
		const bool sameFile = legalName(from).equalsIgnoreCase(legalName(to));
		if (exists(to) && !sameFile)
			return false;
		return fileOf(from).moveFileTo(fileOf(to));
	}

	bool PresetLibrary::remove(const juce::String &name) const
	{
		if (!exists(name))
			return false;
		const auto file = fileOf(name);
		return (removal == Removal::ToTrash && file.moveToTrash()) || file.deleteFile();
	}
}
