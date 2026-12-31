// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <functional>
#include <atomic>
#include "core/modules/InstrumentNames.h"
#include "core/gestures/KnobRests.h"
#include "core/projects/PresetLibrary.h"
#include "core/rolls/SoundRolls.h"
#include "models/scenes/SoundEntry.hpp"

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
		juce::String userCategory(const juce::String &name) const { return library.category(name); }
		static const juce::StringArray &factoryNames();
		// The factory presets in the order of their shelves, by the name of their program; `index` is their rank among the factory programs.
		static const std::vector<SoundEntry> &shelves();
		static juce::String titleOf(const juce::String &name) { return name.fromLastOccurrenceOf("/", false, false).trim(); } // without "Factory"
		// The parameters of a factory preset, brought up to date; nullptr when there is none of that name.
		static std::unique_ptr<juce::XmlElement> factorySound(const juce::String &name);
		// Saves the current sound as `name` (an existing preset of that name is replaced) and selects it.
		bool saveUser(const juce::String &name, const juce::String &category = {});
		bool loadUser(const juce::String &name);
		// A user preset, loaded or not: renamed (refused when the name is taken), put in a category, deleted (what is heard
		// stays). False when there is none of that name or the file operation fails.
		bool renameUser(const juce::String &from, const juce::String &to);
		bool moveUser(const juce::String &name, const juce::String &category) { return library.setCategory(name, category); }
		bool removeUser(const juce::String &name);
		// The rests of the knobs of a preset, which an older session did not keep; none when there is no such preset.
		KnobRests::Values restsOf(const juce::String &name) const;
		// Shows `name` as the loaded preset without loading it (a scene's sound came from it); "" or a preset
		// deleted since: no preset.
		void showLoaded(const juce::String &name);

		// The rolls the loaded sound came with, and those a sound is saved with.
		const SoundRolls::Rolls &rollsOfLoaded() const { return rolls; }
		std::function<SoundRolls::Rolls()> rollsNow;
		// Called when the list of programs or the selected one changes by a save, a rename or a deletion.
		std::function<void()> onProgramsChanged;
		// Called once a whole sound has come into the knobs, under its name.
		std::function<void()> onLoaded;
		// Called after a preset is saved or renamed, so scenes attached to it follow the saved preset.
		std::function<void(const juce::String &)> onPresetSaved;
		std::function<void(const juce::String &, const juce::String &)> onPresetRenamed;

		static constexpr const char *INIT_NAME = "Init";
		static constexpr int NO_PRESET = -1;

	private:
		void parameterChanged(const juce::String &, float) override { dirty.store(true); }
		void listen(bool enable);
		void applyDefaults();
		SoundRolls::Rolls rolls;
		bool applySound(std::unique_ptr<juce::XmlElement> xml);
		bool loadFactory(int slot, int program);
		void setSelection(int index, const juce::String &name);
		void select(const juce::String &name, bool notify = true);
		void listChanged();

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
