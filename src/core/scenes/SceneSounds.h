// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "models/scenes/Lineup.hpp"
#include "models/sequencer/PatternId.hpp"
#include "models/scenes/SceneSound.hpp"
#include "models/modules/Settings.hpp"

namespace instrument
{
	// The scenes' own sounds. Written on the interface's thread, read there and on the solver's: a lock guards
	// them. The audio thread only reads atomics: `version` (0 = the scene has no sound, and every change of a
	// scene's sound gives it a new version), and which instrument a pattern has.
	class SceneSounds
	{
	public:
		using Patterns = std::array<PatternId, SEQ_TRACKS>; // one for each track

		std::uint32_t version(int scene) const;
		bool has(int scene) const { return version(scene) != 0; }
		int instrumentOf(PatternId id) const; // its number (ModuleInstruments)
		Lineup lineup(const Patterns &patterns) const;

		std::optional<SceneSound> get(int scene) const;
		// Gives a scene this sound, whose knobs were turned: only global controls follow across the same preset.
		// Module parameters belong to patterns. Scenes whose sound does not change keep their version.
		void set(int scene, const SceneSound &sound);
		// The same, of a sound that was chosen, pasted or read: it is for this scene alone.
		void place(int scene, const SceneSound &sound);
		void lend(PatternId id, int number); // to a blank pattern, unless one was chosen for it
		// Replaces a saved preset's sound in every scene that uses it. Session parameters are kept per scene, and so are the
		// instruments that some patterns have for themselves.
		void replacePreset(const SceneSound &saved);
		// Renames the preset attached to every matching scene without changing its sound version.
		void renamePreset(const juce::String &oldName, const juce::String &newName);
		void clear(int scene);
		void clearAll();

		// A scene's sound as the solver reads it (every parameter by id), with these instruments; false when it has none.
		bool settingsOf(int scene, const Lineup &lineup, Settings &settings) const;
		std::optional<ModulePart> instrument(int scene, int module, int number) const;

	private:
		void keep(int scene, const SceneSound &sound); // under the lock
		void updateLinked(const SceneSound &sound, int except);
		mutable std::mutex lock;
		std::array<SceneSound, SEQ_SCENES> sounds;
		std::array<std::atomic<std::uint32_t>, SEQ_SCENES> versions{};
		std::array<std::atomic<std::uint32_t>, SEQ_SCENES * NUM_MODULES> plays{}; // four bits a pattern: the number of its instrument
		std::uint32_t lastVersion = 0;
	};
}
