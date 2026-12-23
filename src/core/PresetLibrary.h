// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>
#include <memory>

namespace instrument
{
	// The user's presets: one XML file each in a folder (by default the user's application data folder,
	// "GRMi Monolith/Presets"), so they can be shared by copying files. Message thread only.
	class PresetLibrary
	{
	public:
		// How a deleted preset goes: to the system's trash (the user's library), or for good (a scratch folder).
		enum class Removal
		{
			ToTrash,
			Permanently
		};

		explicit PresetLibrary(juce::File folder = defaultFolder(), Removal removal = Removal::ToTrash);

		static juce::File defaultFolder();

		// Preset names, sorted, without extension.
		juce::StringArray names() const;
		// Saves `state` under a legal file name made of `name`; false when the name is empty or the write fails.
		bool write(const juce::String &name, const juce::XmlElement &state) const;
		// The saved state, or nullptr when there is no such preset or it cannot be read.
		std::unique_ptr<juce::XmlElement> read(const juce::String &name) const;
		bool exists(const juce::String &name) const;
		// Renames a preset; refused (false) when it does not exist, the new name is empty or already taken.
		bool rename(const juce::String &from, const juce::String &to) const;
		// Deletes a preset as the library's Removal says (deleted for good when there is no trash); false when it
		// does not exist.
		bool remove(const juce::String &name) const;
		// The name a preset saved as `name` is listed under (made legal for the file system).
		static juce::String legalName(const juce::String &name);

		static constexpr const char *FILE_EXTENSION = ".grmpreset";

	private:
		juce::File fileOf(const juce::String &name) const;

		juce::File folder;
		Removal removal;
	};
}
