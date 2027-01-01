// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <optional>
#include "core/midi/MidiLearnManager.h"
#include "core/projects/Preferences.h"
#include "core/projects/PresetLibrary.h"
#include "models/midi/MappingProfile.hpp"

namespace instrument
{
	// What every control moves, one file each: any project can take it. Message thread only.
	class MappingLibrary
	{
	public:
		MappingLibrary(juce::File folder, Preferences &preferences, PresetLibrary::Removal removal = PresetLibrary::Removal::ToTrash);

		static MappingProfile capture(const MidiLearnManager &learn);
		static void apply(MidiLearnManager &learn, const MappingProfile &mapping); // in place of all there was

		const PresetLibrary &files() const { return library; }
		bool save(const juce::String &name, const MappingProfile &mapping) const;
		std::optional<MappingProfile> read(const juce::String &name) const;

		std::unique_ptr<juce::XmlElement> ofNewProject() const; // as a session has it; without any link when none was chosen

		static constexpr const char *FOLDER = "Mappings"; // in that of the presets

	private:
		static MappingProfile profile(const juce::String &name, const juce::XmlElement &xml);
		PresetLibrary library;
		Preferences &kept;
	};
}
