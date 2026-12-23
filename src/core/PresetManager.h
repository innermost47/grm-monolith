// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <atomic>
#include "core/InstrumentNames.h"
#include "core/KnobRests.h"
#include "core/PresetLibrary.h"

namespace instrument
{
	// Keep legacy host indices for Init and user files. Embedded factory programs follow them.
	// Factory names contain a slash, which cannot occur in a user filename. Message thread only.
	class PresetManager : private juce::AudioProcessorValueTreeState::Listener
	{
	public:
		PresetManager(juce::AudioProcessorValueTreeState &apvts, InstrumentNames &names, KnobRests &rests, juce::File presetFolder);
		~PresetManager() override;
		bool isDirty() const { return dirty.load(); }
		void restoreDirty(bool edited) { dirty.store(edited); }
		bool discardChanges();

		int programCount() const;
		juce::String programName(int index) const;
		void loadProgram(int index);
		// The loaded program, or NO_PRESET once the loaded preset is deleted (the sound stays, under no name).
		int currentProgram() const { return current; }
		// Cached by name so a host snapshot needs no directory scan and survives changes in file order.
		juce::String currentName() const;
		bool isUserPreset() const { return current > 0 && !factorySelected; }
		bool hasUserPreset(const juce::String &name) const { return library.exists(name); }

		juce::StringArray userPresetNames() const { return library.names(); }
		static const juce::StringArray &factoryNames();
		// The parameters of a factory preset, brought up to date; nullptr when there is none of that name.
		static std::unique_ptr<juce::XmlElement> factorySound(const juce::String &name);
		// Saves the current sound as `name` (an existing preset of that name is replaced) and selects it.
		bool saveUser(const juce::String &name);
		bool loadUser(const juce::String &name);
		// The loaded user preset: saved again with the current sound, renamed (refused when the name is taken),
		// deleted. False when no user preset is loaded or the file operation fails.
		bool saveCurrent();
		bool renameCurrent(const juce::String &name);
		bool removeCurrent();
		// The rests of the knobs of a preset, which an older session did not keep; none when there is no such preset.
		KnobRests::Values restsOf(const juce::String &name) const;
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
		void parameterChanged(const juce::String &, float) override { dirty.store(true); }
		void listen(bool enable);
		void applyDefaults();
		bool applySound(std::unique_ptr<juce::XmlElement> xml);
		bool loadFactory(int slot, int program);
		void setSelection(int index, const juce::String &name);
		void select(const juce::String &name, bool notify = true);

		juce::AudioProcessorValueTreeState &apvts;
		InstrumentNames &names; // of the current sound
		KnobRests &rests;
		PresetLibrary library;
		int current = 0;
		bool factorySelected = false;
		mutable juce::CriticalSection nameLock;
		juce::String selectedName{INIT_NAME};
		std::atomic<bool> dirty{false};
	};
}
