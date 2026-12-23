// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <optional>
#include <vector>
#include "core/CoreConstants.hpp"
#include "models/SceneSound.hpp"
#include "models/Settings.hpp"

namespace instrument
{
	// The scenes' own sounds. Written on the interface's thread, read there and on the solver's: a lock guards
	// them. The audio thread only reads `version`, an atomic: 0 = the scene has no sound, and every change of a
	// scene's sound gives it a new version.
	class SceneSounds
	{
	public:
		std::uint32_t version(int scene) const;
		bool has(int scene) const { return version(scene) != 0; }

		std::optional<SceneSound> get(int scene) const;
		// Gives a scene this sound and shares its unsaved values with scenes using the same preset name.
		// Scenes whose sound does not change keep their version.
		void set(int scene, const SceneSound &sound);
		// Replaces a saved preset's sound in every scene that uses it. Session parameters are kept per scene.
		void replacePreset(const SceneSound &saved);
		// Renames the preset attached to every matching scene without changing its sound version.
		void renamePreset(const juce::String &oldName, const juce::String &newName);
		void clear(int scene);
		void clearAll();

		// A scene's sound as the solver reads it (every parameter by id); false when it has none.
		bool settingsOf(int scene, Settings &settings) const;

	private:
		void updateLinked(const SceneSound &sound, int except);
		mutable std::mutex lock;
		std::array<SceneSound, SEQ_SCENES> sounds;
		std::array<std::atomic<std::uint32_t>, SEQ_SCENES> versions{};
		std::uint32_t lastVersion = 0;
	};
}
