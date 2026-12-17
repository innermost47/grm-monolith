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
#include "models/PatternSound.hpp"
#include "models/Settings.hpp"

namespace instrument
{
	// The patterns' own sounds. Written on the interface's thread, read there and on the solver's: a lock guards
	// them. The audio thread only reads `version`, an atomic: 0 = the pattern has no sound, and every change of a
	// pattern's sound gives it a new version.
	class PatternSounds
	{
	public:
		std::uint32_t version(int pattern) const;
		bool has(int pattern) const { return version(pattern) != 0; }

		std::optional<PatternSound> get(int pattern) const;
		// Gives a pattern this sound and shares its unsaved values with patterns using the same preset name.
		// Patterns whose sound does not change keep their version.
		void set(int pattern, const PatternSound &sound);
		// Replaces a saved preset's sound in every pattern that uses it. Session parameters are kept per pattern.
		void replacePreset(const juce::String &preset, const std::vector<float> &values);
		// Renames the preset attached to every matching pattern without changing its sound version.
		void renamePreset(const juce::String &oldName, const juce::String &newName);
		void clear(int pattern);
		void clearAll();

		// A pattern's sound as the solver reads it (every parameter by id); false when it has none.
		bool settingsOf(int pattern, Settings &settings) const;

	private:
		void updateLinked(const juce::String &preset, const std::vector<float> &values, bool dirty, int except);
		mutable std::mutex lock;
		std::array<PatternSound, SEQ_PATTERNS> sounds;
		std::array<std::atomic<std::uint32_t>, SEQ_PATTERNS> versions{};
		std::uint32_t lastVersion = 0;
	};
}
