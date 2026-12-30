// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/projects/PresetLibrary.h"
#include "models/room/RoomKeyLayout.hpp"

namespace instrument
{
	// How the keys move the four modules, given and taken back as a whole, and the user's own, one file each: every project
	// finds them. Message thread only.
	class RoomKeyLibrary
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		explicit RoomKeyLibrary(juce::File folder, PresetLibrary::Removal removal = PresetLibrary::Removal::ToTrash);

		static RoomKeyLayout capture(const State &state);
		static void apply(State &state, const RoomKeyLayout &layout); // the keys move the modules from then on

		const PresetLibrary &files() const { return library; }
		bool save(const juce::String &name, const RoomKeyLayout &layout) const;
		std::optional<RoomKeyLayout> read(const juce::String &name) const;

		static constexpr const char *FOLDER = "Key distances"; // in that of the presets

	private:
		PresetLibrary library;
	};
}
