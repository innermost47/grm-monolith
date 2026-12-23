// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SceneSounds.h"
#include "core/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		bool isScene(int scene) { return scene >= 0 && scene < SEQ_SCENES; }
	}

	std::uint32_t SceneSounds::version(int scene) const
	{
		return isScene(scene) ? versions[static_cast<size_t>(scene)].load() : 0;
	}

	std::optional<SceneSound> SceneSounds::get(int scene) const
	{
		if (!isScene(scene))
			return std::nullopt;
		const std::lock_guard<std::mutex> guard(lock); // checked under the lock: a clear may come in between
		if (!has(scene))
			return std::nullopt;
		return sounds[static_cast<size_t>(scene)];
	}

	void SceneSounds::set(int scene, const SceneSound &sound)
	{
		if (!isScene(scene) || sound.values.size() != ParameterRegistry::definitions().size())
			return;
		const std::lock_guard<std::mutex> guard(lock);

		auto &target = sounds[static_cast<size_t>(scene)];
		target.dirty = sound.dirty;
		target.names = sound.names; // not heard, nor the rests of the knobs: the sound keeps its version
		target.rests = sound.rests;
		auto &targetVersion = versions[static_cast<size_t>(scene)];
		if (targetVersion.load() == 0 || target.values != sound.values || target.preset != sound.preset)
		{
			target = sound;
			targetVersion.store(++lastVersion);
		}

		// A scene edit is an unsaved edit to its loaded preset. Keep every other scene using that preset on the
		// same sound immediately; session parameters remain local to each scene.
		if (sound.preset.isNotEmpty())
			updateLinked(sound, scene);
	}

	void SceneSounds::replacePreset(const SceneSound &saved)
	{
		if (saved.preset.isEmpty() || saved.values.size() != ParameterRegistry::definitions().size())
			return;
		const std::lock_guard<std::mutex> guard(lock);
		updateLinked(saved, -1);
	}

	void SceneSounds::updateLinked(const SceneSound &sound, int except)
	{
		const auto &defs = ParameterRegistry::definitions();
		for (int p = 0; p < SEQ_SCENES; ++p)
		{
			if (p == except || !has(p))
				continue;
			auto &held = sounds[static_cast<size_t>(p)];
			if (held.preset != sound.preset)
				continue;
			held.dirty = sound.dirty;
			held.names = sound.names;
			held.rests = sound.rests;
			bool changed = false;
			for (size_t i = 0; i < defs.size(); ++i)
			{
				if (defs[i].session || held.values[i] == sound.values[i])
					continue;
				held.values[i] = sound.values[i];
				changed = true;
			}
			if (changed)
				versions[static_cast<size_t>(p)].store(++lastVersion);
		}
	}

	void SceneSounds::renamePreset(const juce::String &oldName, const juce::String &newName)
	{
		if (oldName.isEmpty() || newName.isEmpty() || oldName == newName)
			return;
		const std::lock_guard<std::mutex> guard(lock);
		for (int p = 0; p < SEQ_SCENES; ++p)
			if (has(p) && sounds[static_cast<size_t>(p)].preset == oldName)
				sounds[static_cast<size_t>(p)].preset = newName;
	}

	void SceneSounds::clear(int scene)
	{
		if (!isScene(scene))
			return;
		const std::lock_guard<std::mutex> guard(lock);
		versions[static_cast<size_t>(scene)].store(0);
		sounds[static_cast<size_t>(scene)] = {};
	}

	void SceneSounds::clearAll()
	{
		for (int p = 0; p < SEQ_SCENES; ++p)
			clear(p);
	}

	bool SceneSounds::settingsOf(int scene, Settings &settings) const
	{
		if (!isScene(scene))
			return false;
		const auto &defs = ParameterRegistry::definitions();
		const std::lock_guard<std::mutex> guard(lock);
		if (!has(scene))
			return false;
		const auto &values = sounds[static_cast<size_t>(scene)].values;
		for (size_t i = 0; i < defs.size(); ++i)
			settings.values[defs[i].id] = values[i];
		return true;
	}
}
