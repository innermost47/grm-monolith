// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SceneSounds.h"
#include "core/InstrumentKnobs.h"
#include "core/ParameterRegistry.h"
#include "core/PatternInstruments.h"

namespace instrument
{
	namespace
	{
		constexpr int NUMBER_BITS = 4;
		constexpr std::uint32_t NUMBER_MASK = (1u << NUMBER_BITS) - 1u;
		static_assert(SEQ_PATTERNS * NUMBER_BITS <= 32, "the patterns of a track share one word");

		bool isScene(int scene) { return scene >= 0 && scene < SEQ_SCENES; }
		bool isWhole(const SceneSound &sound) { return sound.values.size() == ParameterRegistry::definitions().size(); }
		std::size_t wordOf(int scene, int module) { return static_cast<std::size_t>(scene * NUM_MODULES + module); }

		std::uint32_t packed(const ModuleInstruments &all)
		{
			std::uint32_t word = 0;
			for (int p = 0; p < SEQ_PATTERNS; ++p)
				word |= (static_cast<std::uint32_t>(all.number(p)) & NUMBER_MASK) << p * NUMBER_BITS;
			return word;
		}

		// Whether the same instruments are there, whichever is shown.
		bool saysTheSame(SceneSound one, const SceneSound &other)
		{
			PatternInstruments::show(one, PatternInstruments::shown(other));
			if (one.values != other.values || one.preset != other.preset)
				return false;
			for (std::size_t m = 0; m < one.instruments.size(); ++m)
			{
				const auto &mine = one.instruments[m].others, &its = other.instruments[m].others;
				if (mine.size() != its.size() || !std::equal(mine.begin(), mine.end(), its.begin(), [](const auto &a, const auto &b) { return a.first == b.first && a.second.values == b.second.values; }))
					return false;
			}
			return true;
		}
	}

	std::uint32_t SceneSounds::version(int scene) const
	{
		return isScene(scene) ? versions[static_cast<size_t>(scene)].load() : 0;
	}

	int SceneSounds::instrumentOf(PatternId id) const
	{
		return id.valid() && id.track < NUM_MODULES ? static_cast<int>(plays[wordOf(id.scene, id.track)].load() >> id.pattern * NUMBER_BITS & NUMBER_MASK) : 0;
	}

	Lineup SceneSounds::lineup(const Patterns &patterns) const
	{
		Lineup found;
		for (std::size_t m = 0; m < found.of.size(); ++m)
			found.of[m] = static_cast<std::uint8_t>(instrumentOf(patterns[m]));
		return found;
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

	void SceneSounds::keep(int scene, const SceneSound &sound)
	{
		auto &target = sounds[static_cast<size_t>(scene)];
		auto &targetVersion = versions[static_cast<size_t>(scene)];
		// The names are not heard, nor the rests of the knobs: the sound keeps its version.
		const bool changed = targetVersion.load() == 0 || !saysTheSame(target, sound);
		target = sound;
		for (int m = 0; m < NUM_MODULES; ++m)
			plays[wordOf(scene, m)].store(packed(sound.instruments[static_cast<size_t>(m)]));
		if (changed)
			targetVersion.store(++lastVersion);
	}

	void SceneSounds::place(int scene, const SceneSound &sound)
	{
		if (!isScene(scene) || !isWhole(sound))
			return;
		const std::lock_guard<std::mutex> guard(lock);
		keep(scene, sound);
	}

	void SceneSounds::set(int scene, const SceneSound &sound)
	{
		if (!isScene(scene) || !isWhole(sound))
			return;
		const std::lock_guard<std::mutex> guard(lock);
		const bool edits = has(scene) && sound.preset.isNotEmpty() && sounds[static_cast<size_t>(scene)].preset == sound.preset;
		if (!edits)
			return keep(scene, sound);
		if (sounds[static_cast<size_t>(scene)] == sound)
			return;
		const auto before = sounds[static_cast<size_t>(scene)];
		keep(scene, sound);
		// A scene edit is an unsaved edit to its loaded preset. Keep every other scene using that preset on the
		// same sound immediately; session parameters remain local to each scene.
		updateLinked(before, sound, scene);
	}

	void SceneSounds::lend(PatternId id, int number)
	{
		if (!id.valid() || id.track >= NUM_MODULES || instrumentOf(id) == number)
			return;
		const std::lock_guard<std::mutex> guard(lock);
		if (!has(id.scene))
			return; // it has no instruments of its own yet
		auto &all = sounds[static_cast<size_t>(id.scene)].instruments[static_cast<size_t>(id.track)];
		if (all.isSettled(id.pattern))
			return;
		all.of[static_cast<size_t>(id.pattern)] = static_cast<std::uint8_t>(number);
		plays[wordOf(id.scene, id.track)].store(packed(all));
	}

	void SceneSounds::replacePreset(const SceneSound &saved)
	{
		if (saved.preset.isEmpty() || !isWhole(saved))
			return;
		const std::lock_guard<std::mutex> guard(lock);
		for (int p = 0; p < SEQ_SCENES; ++p)
		{
			if (!has(p) || sounds[static_cast<size_t>(p)].preset != saved.preset)
				continue;
			auto next = saved;
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const auto &held = sounds[static_cast<size_t>(p)];
				if (!held.instruments[static_cast<size_t>(m)].others.empty())
					PatternInstruments::restore(next, held, m);
				else
					next.instruments[static_cast<size_t>(m)] = held.instruments[static_cast<size_t>(m)];
			}
			const auto &defs = ParameterRegistry::definitions();
			for (size_t i = 0; i < defs.size(); ++i)
				if (defs[i].session)
					next.values[i] = sounds[static_cast<size_t>(p)].values[i];
			keep(p, next);
		}
	}

	void SceneSounds::updateLinked(const SceneSound &before, const SceneSound &sound, int except)
	{
		const auto &defs = ParameterRegistry::definitions();
		std::array<std::optional<std::pair<ModulePart, ModulePart>>, NUM_MODULES> turned; // an instrument, before and after
		for (int m = 0; m < NUM_MODULES; ++m)
			if (const auto i = static_cast<size_t>(m); before.instruments[i].shown == sound.instruments[i].shown)
				if (auto was = PatternInstruments::take(before, m), is = PatternInstruments::take(sound, m); !(was == is))
					turned[i].emplace(std::move(was), std::move(is));
		for (int p = 0; p < SEQ_SCENES; ++p)
		{
			if (p == except || !has(p) || sounds[static_cast<size_t>(p)].preset != sound.preset)
				continue;
			auto next = sounds[static_cast<size_t>(p)];
			next.dirty = sound.dirty;
			for (size_t i = 0; i < defs.size(); ++i)
				if (!defs[i].session && InstrumentKnobs::moduleOf(i) < 0)
				{
					next.values[i] = sound.values[i];
					if (i < next.rests.size() && i < sound.rests.size())
						next.rests[i] = sound.rests[i];
				}
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const auto &change = turned[static_cast<size_t>(m)];
				if (!change)
					continue;
				if (PatternInstruments::take(next, m).sameAs(change->first))
					PatternInstruments::put(next, m, change->second);
				for (auto &[number, part] : next.instruments[static_cast<size_t>(m)].others)
					if (part.sameAs(change->first))
						part = change->second;
			}
			keep(p, next);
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
		for (int m = 0; m < NUM_MODULES; ++m)
			plays[wordOf(scene, m)].store(0);
	}

	void SceneSounds::clearAll()
	{
		for (int p = 0; p < SEQ_SCENES; ++p)
			clear(p);
	}

	bool SceneSounds::settingsOf(int scene, const Lineup &lineup, Settings &settings) const
	{
		if (!isScene(scene))
			return false;
		const auto &defs = ParameterRegistry::definitions();
		const std::lock_guard<std::mutex> guard(lock);
		if (!has(scene))
			return false;
		const auto &sound = sounds[static_cast<size_t>(scene)];
		for (size_t i = 0; i < defs.size(); ++i)
			settings.values[defs[i].id] = sound.values[i];
		for (int m = 0; m < NUM_MODULES; ++m)
			if (lineup.number(m) != sound.instruments[static_cast<size_t>(m)].shown)
				if (const auto part = PatternInstruments::find(sound, m, lineup.number(m)))
					PatternInstruments::put(settings, m, *part);
		return true;
	}

	std::optional<ModulePart> SceneSounds::instrument(int scene, int module, int number) const
	{
		if (!isScene(scene))
			return std::nullopt;
		const std::lock_guard<std::mutex> guard(lock);
		return has(scene) ? PatternInstruments::find(sounds[static_cast<size_t>(scene)], module, number) : std::nullopt;
	}
}
