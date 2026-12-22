// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/PresetLibrary.h"
#include "models/ModuleSound.hpp"

namespace instrument
{
	// The sounds a single module can take: those of the modules of the factory presets, and the user's, one file each.
	// A sound is the body, what excites it and its gestures. Where the module sits, what plays it and its part of the
	// keyboard stay as they are. Message thread only.
	class ModuleSounds
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		explicit ModuleSounds(juce::File folder, PresetLibrary::Removal removal = PresetLibrary::Removal::ToTrash);

		// Named after their preset, and after their instrument too when the preset has several.
		static const std::vector<ModuleSound> &factory();
		static bool carries(const std::string &suffix);
		static ModuleSound capture(const State &state, int module);
		static void apply(State &state, int module, const ModuleSound &sound);

		juce::StringArray names() const { return library.names(); }
		bool exists(const juce::String &name) const { return library.exists(name); }
		bool save(const juce::String &name, const ModuleSound &sound) const;
		std::optional<ModuleSound> read(const juce::String &name) const;
		bool remove(const juce::String &name) const { return library.remove(name); }

		static constexpr const char *FOLDER = "Modules"; // in that of the presets

	private:
		static ModuleSound extract(const juce::XmlElement &parameters, int module);
		PresetLibrary library;
	};
}
