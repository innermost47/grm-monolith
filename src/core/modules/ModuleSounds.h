// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/gestures/KnobRests.h"
#include "core/projects/PresetLibrary.h"
#include "core/scenes/SavedParameters.h"
#include "models/modules/ModuleSound.hpp"

namespace instrument
{
	// The sounds a single module can take: those of the modules of the factory presets, and the user's, one file each.
	// A sound is the instrument (InstrumentKnobs) and the gestures it makes on itself: where the module sits stays as it is. Message thread only.
	class ModuleSounds
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		explicit ModuleSounds(juce::File folder, PresetLibrary::Removal removal = PresetLibrary::Removal::ToTrash);

		// Named after their preset, and after their instrument too when the preset has several.
		static const std::vector<ModuleSound> &factory();
		static const ModuleSound &initial(); // as a new module is, before anybody turned anything
		static std::optional<ModuleSound> ofPreset(const juce::String &title, int module); // of a factory preset, as it is there
		static ModuleSound capture(const State &state, int module);
		static void apply(State &state, KnobRests &rests, int module, const ModuleSound &sound);
		static ModuleSound ofParameters(const SavedParameters &parameters, int module) { return extract(parameters, module); }
		static std::unique_ptr<juce::XmlElement> toXml(const ModuleSound &sound);
		static std::optional<ModuleSound> fromXml(juce::XmlElement &saved); // brought up to date

		const PresetLibrary &files() const { return library; }
		bool save(const juce::String &name, const ModuleSound &sound, const juce::String &category = {}) const;
		std::optional<ModuleSound> read(const juce::String &name) const;

		static constexpr const char *FOLDER = "Modules"; // in that of the presets

	private:
		static ModuleSound extract(const SavedParameters &parameters, int module);
		PresetLibrary library;
	};
}
