// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>
#include <memory>

namespace instrument
{
	// The user's presets: one XML file each in a folder (by default the user's application data folder,
	// "GRM Monolith/Presets"), so they can be shared by copying files. Message thread only.
	class PresetLibrary
	{
	public:
		explicit PresetLibrary(juce::File folder = defaultFolder());

		static juce::File defaultFolder();

		// Preset names, sorted, without extension.
		juce::StringArray names() const;
		// Saves `state` under a legal file name made of `name`; false when the name is empty or the write fails.
		bool write(const juce::String &name, const juce::XmlElement &state) const;
		// The saved state, or nullptr when there is no such preset or it cannot be read.
		std::unique_ptr<juce::XmlElement> read(const juce::String &name) const;

		static constexpr const char *FILE_EXTENSION = ".grmpreset";

	private:
		juce::File folder;
	};
}
