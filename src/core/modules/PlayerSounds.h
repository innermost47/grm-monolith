// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/gestures/KnobRests.h"
#include "core/projects/PresetLibrary.h"
#include "models/modules/PlayerSound.hpp"

namespace instrument
{
	// Several modules that one musician plays, taken as one sound: their instruments, where they stand beside each other, what Feel
	// makes of them, and their tie. No other module is touched. The factory's come from its templates; the artist's are one file each.
	class PlayerSounds
	{
	public:
		using State = juce::AudioProcessorValueTreeState;
		explicit PlayerSounds(juce::File folder, PresetLibrary::Removal removal = PresetLibrary::Removal::ToTrash) : library(std::move(folder), removal) {}

		static const std::vector<PlayerSound> &factory();
		static PlayerSound capture(const State &state, unsigned modules); // one bit each
		// `places`: a module for each of its instruments.
		static void apply(State &state, KnobRests &rests, const std::vector<int> &places, const PlayerSound &sound);
		// Where so many modules go when they are asked for on this one: there, on those of the same musician, on those that are off, then
		// on the others. Empty when there are not that many.
		static std::vector<int> placesFor(State &state, int module, std::size_t count);
		static bool isOff(const State &state, int module);

		const PresetLibrary &files() const { return library; }
		bool save(const juce::String &name, const PlayerSound &sound, const juce::String &category = {}) const;
		std::optional<PlayerSound> read(const juce::String &name) const;

		static constexpr const char *FOLDER = "Players"; // in that of the presets

	private:
		PresetLibrary library;
	};
}
