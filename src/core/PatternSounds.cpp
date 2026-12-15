// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PatternSounds.h"
#include "core/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		bool isPattern(int pattern) { return pattern >= 0 && pattern < SEQ_PATTERNS; }
	}

	std::uint32_t PatternSounds::version(int pattern) const
	{
		return isPattern(pattern) ? versions[static_cast<size_t>(pattern)].load() : 0;
	}

	std::optional<PatternSound> PatternSounds::get(int pattern) const
	{
		if (!isPattern(pattern))
			return std::nullopt;
		const std::lock_guard<std::mutex> guard(lock); // checked under the lock: a clear may come in between
		if (!has(pattern))
			return std::nullopt;
		return sounds[static_cast<size_t>(pattern)];
	}

	void PatternSounds::set(int pattern, const PatternSound &sound)
	{
		if (!isPattern(pattern) || sound.values.size() != ParameterRegistry::definitions().size())
			return;
		const auto &defs = ParameterRegistry::definitions();
		const std::lock_guard<std::mutex> guard(lock);

		auto &target = sounds[static_cast<size_t>(pattern)];
		auto &targetVersion = versions[static_cast<size_t>(pattern)];
		if (targetVersion.load() == 0 || target.values != sound.values || target.preset != sound.preset)
		{
			target = sound;
			targetVersion.store(++lastVersion);
		}

		// A pattern edit is an unsaved edit to its loaded preset. Keep every other pattern using that preset on the
		// same sound immediately; session parameters remain local to each pattern.
		if (sound.preset.isEmpty())
			return;
		for (int p = 0; p < SEQ_PATTERNS; ++p)
		{
			if (p == pattern || !has(p))
				continue;
			auto &linked = sounds[static_cast<size_t>(p)];
			if (linked.preset != sound.preset)
				continue;
			bool changed = false;
			for (size_t i = 0; i < defs.size(); ++i)
			{
				if (defs[i].session || linked.values[i] == sound.values[i])
					continue;
				linked.values[i] = sound.values[i];
				changed = true;
			}
			if (changed)
				versions[static_cast<size_t>(p)].store(++lastVersion);
		}
	}

	void PatternSounds::replacePreset(const juce::String &preset, const std::vector<float> &values)
	{
		const auto &defs = ParameterRegistry::definitions();
		if (preset.isEmpty() || values.size() != defs.size())
			return;
		const std::lock_guard<std::mutex> guard(lock);
		for (int p = 0; p < SEQ_PATTERNS; ++p)
		{
			if (!has(p))
				continue;
			auto &held = sounds[static_cast<size_t>(p)];
			if (held.preset != preset)
				continue;
			bool changed = false;
			for (size_t i = 0; i < defs.size(); ++i)
			{
				if (defs[i].session || held.values[i] == values[i])
					continue;
				held.values[i] = values[i];
				changed = true;
			}
			if (changed)
				versions[static_cast<size_t>(p)].store(++lastVersion);
		}
	}

	void PatternSounds::renamePreset(const juce::String &oldName, const juce::String &newName)
	{
		if (oldName.isEmpty() || newName.isEmpty() || oldName == newName)
			return;
		const std::lock_guard<std::mutex> guard(lock);
		for (int p = 0; p < SEQ_PATTERNS; ++p)
			if (has(p) && sounds[static_cast<size_t>(p)].preset == oldName)
				sounds[static_cast<size_t>(p)].preset = newName;
	}

	void PatternSounds::clear(int pattern)
	{
		if (!isPattern(pattern))
			return;
		const std::lock_guard<std::mutex> guard(lock);
		versions[static_cast<size_t>(pattern)].store(0);
		sounds[static_cast<size_t>(pattern)] = {};
	}

	void PatternSounds::clearAll()
	{
		for (int p = 0; p < SEQ_PATTERNS; ++p)
			clear(p);
	}

	bool PatternSounds::settingsOf(int pattern, Settings &settings) const
	{
		if (!isPattern(pattern))
			return false;
		const auto &defs = ParameterRegistry::definitions();
		const std::lock_guard<std::mutex> guard(lock);
		if (!has(pattern))
			return false;
		const auto &values = sounds[static_cast<size_t>(pattern)].values;
		for (size_t i = 0; i < defs.size(); ++i)
			settings.values[defs[i].id] = values[i];
		return true;
	}
}
