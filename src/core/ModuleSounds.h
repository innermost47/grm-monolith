// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/KnobRests.h"
#include "core/PresetLibrary.h"
#include "core/SavedParameters.h"
#include "models/ModuleSound.hpp"

namespace instrument
{
	// The sounds a single module can take: those of the modules of the factory presets, and the user's, one file each.
	// A sound is the body, what excites it and the gestures it makes on itself. Where the module sits, what plays it, its part of the
	// keyboard and its scale stay as they are. Message thread only.
	class ModuleSounds
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		explicit ModuleSounds(juce::File folder, PresetLibrary::Removal removal = PresetLibrary::Removal::ToTrash);

		// Named after their preset, and after their instrument too when the preset has several.
		static const std::vector<ModuleSound> &factory();
		static std::optional<ModuleSound> ofPreset(const juce::String &title, int module); // of a factory preset, as it is there
		static bool carries(const std::string &suffix);
		static ModuleSound capture(const State &state, int module);
		static void apply(State &state, KnobRests &rests, int module, const ModuleSound &sound);

		const PresetLibrary &files() const { return library; }
		bool save(const juce::String &name, const ModuleSound &sound, const juce::String &category = {}) const;
		std::optional<ModuleSound> read(const juce::String &name) const;

		static constexpr const char *FOLDER = "Modules"; // in that of the presets

	private:
		static ModuleSound extract(const SavedParameters &parameters, int module);
		PresetLibrary library;
	};
}
