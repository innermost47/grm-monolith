// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace instrument
{
	// Factory and user presets of the whole instrument (every parameter). Message thread only.
	// User presets are XML files in the user's application data folder, "GRM Monolith/Presets".
	class PresetManager
	{
	public:
		explicit PresetManager(juce::AudioProcessorValueTreeState &apvts);

		int factoryCount() const;
		juce::String factoryName(int index) const;
		juce::String factoryCategory(int index) const;
		void applyFactory(int index);
		int currentFactory() const { return current; }

		juce::StringArray userPresetNames() const;
		bool saveUser(const juce::String &name);
		bool loadUser(const juce::String &name);

		static juce::File userDirectory();

	private:
		static constexpr const char *FILE_EXTENSION = ".grmpreset";

		juce::AudioProcessorValueTreeState &apvts;
		int current = 0;
	};
}
