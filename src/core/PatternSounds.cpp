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
		const std::lock_guard<std::mutex> guard(lock);
		auto &held = sounds[static_cast<size_t>(pattern)];
		auto &heldVersion = versions[static_cast<size_t>(pattern)];
		if (heldVersion.load() != 0 && held.values == sound.values && held.preset == sound.preset)
			return;
		held = sound;
		heldVersion.store(++lastVersion);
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
