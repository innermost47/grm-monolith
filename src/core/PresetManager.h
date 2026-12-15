// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include "core/PresetLibrary.h"

namespace instrument
{
	// The instrument's presets as the host and the preset bar see them: program 0 is Init (every parameter at
	// its default), then the user's presets (PresetLibrary). There are no factory sounds. A preset is a sound
	// (PresetState): the session's parameters are neither saved in it nor changed by it. Message thread only.
	class PresetManager
	{
	public:
		explicit PresetManager(juce::AudioProcessorValueTreeState &apvts);

		int programCount() const;
		juce::String programName(int index) const;
		void loadProgram(int index);
		// The loaded program, or NO_PRESET once the loaded preset is deleted (the sound stays, under no name).
		int currentProgram() const { return current; }
		juce::String currentName() const;
		bool isUserPreset() const { return current > 0; }
		bool hasUserPreset(const juce::String &name) const { return library.exists(name); }

		juce::StringArray userPresetNames() const { return library.names(); }
		// Saves the current sound as `name` (an existing preset of that name is replaced) and selects it.
		bool saveUser(const juce::String &name);
		bool loadUser(const juce::String &name);
		// The loaded user preset: saved again with the current sound, renamed (refused when the name is taken),
		// deleted. False when no user preset is loaded or the file operation fails.
		bool saveCurrent();
		bool renameCurrent(const juce::String &name);
		bool removeCurrent();
		// Shows `name` as the loaded preset without loading it (a pattern's sound came from it); "" or a preset
		// deleted since: no preset.
		void showLoaded(const juce::String &name);

		// Called when the list of programs or the selected one changes by a save, a rename or a deletion.
		std::function<void()> onProgramsChanged;
		// Called after a preset is saved or renamed, so patterns attached to it follow the saved preset.
		std::function<void(const juce::String &)> onPresetSaved;
		std::function<void(const juce::String &, const juce::String &)> onPresetRenamed;

		static constexpr const char *INIT_NAME = "Init";
		static constexpr int NO_PRESET = -1;

	private:
		void applyDefaults();
		void select(const juce::String &name);

		juce::AudioProcessorValueTreeState &apvts;
		PresetLibrary library;
		int current = 0;
	};
}
