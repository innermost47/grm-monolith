// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/projects/PresetLibrary.h"
#include "models/tuning/TuningProfile.hpp"

namespace instrument
{
	// The scale a module plays, given and taken back, and the user's own, one file each. Message thread only.
	class TuningLibrary
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		explicit TuningLibrary(juce::File folder, PresetLibrary::Removal removal = PresetLibrary::Removal::ToTrash);

		static TuningProfile capture(const State &state, int module);
		static void apply(State &state, int module, const TuningProfile &scale); // a scale of any tonic keeps the module's

		const PresetLibrary &files() const { return library; }
		bool save(const juce::String &name, const TuningProfile &scale) const;
		std::optional<TuningProfile> read(const juce::String &name) const;

		static constexpr const char *FOLDER = "Tunings"; // in that of the presets

	private:
		PresetLibrary library;
	};
}
