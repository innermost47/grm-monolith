// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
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
		int currentProgram() const { return current; }

		juce::StringArray userPresetNames() const { return library.names(); }
		bool saveUser(const juce::String &name);
		bool loadUser(const juce::String &name);

		static constexpr const char *INIT_NAME = "Init";

	private:
		void applyDefaults();

		juce::AudioProcessorValueTreeState &apvts;
		PresetLibrary library;
		int current = 0;
	};
}
