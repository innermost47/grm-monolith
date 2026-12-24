// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PatternInstruments.h"
#include <algorithm>
#include "core/InstrumentKnobs.h"
#include "core/ModuleInstrument.h"
#include "core/ParameterRegistry.h"
#include "models/ModuleGeom.hpp"

namespace instrument
{
	namespace
	{
		ModuleInstruments &of(SceneSound &sound, int module) { return sound.instruments[static_cast<std::size_t>(module)]; }
		const ModuleInstruments &of(const SceneSound &sound, int module) { return sound.instruments[static_cast<std::size_t>(module)]; }

		std::vector<float> gathered(const std::vector<float> &values, int module)
		{
			std::vector<float> found;
			for (const auto place : InstrumentKnobs::of(module))
				if (place < values.size())
					found.push_back(values[place]);
			return found;
		}

		void scatter(std::vector<float> &values, int module, const std::vector<float> &part)
		{
			const auto &places = InstrumentKnobs::of(module);
			for (std::size_t i = 0; i < std::min(places.size(), part.size()); ++i)
				if (places[i] < values.size())
					values[places[i]] = part[i];
		}

		// Whether they are the same instrument, whatever its knobs have become.
		bool alike(const SceneSound &sound, int module, const ModulePart &a, const ModulePart &b)
		{
			auto one = sound, other = sound;
			PatternInstruments::put(one, module, a);
			PatternInstruments::put(other, module, b);
			return InstrumentKnobs::picked(one.values, other.values) == 0;
		}
	}

	ModulePart PatternInstruments::take(const SceneSound &sound, int module)
	{
		return {gathered(sound.values, module), gathered(sound.rests, module), sound.names[static_cast<std::size_t>(module)]};
	}

	std::optional<ModulePart> PatternInstruments::find(const SceneSound &sound, int module, int number)
	{
		const auto &all = of(sound, module);
		if (number == all.shown)
			return take(sound, module);
		const auto found = all.others.find(number);
		return found != all.others.end() ? std::make_optional(found->second) : std::nullopt;
	}

	void PatternInstruments::put(SceneSound &sound, int module, const ModulePart &part)
	{
		scatter(sound.values, module, part.values);
		scatter(sound.rests, module, part.rests);
		sound.names[static_cast<std::size_t>(module)] = part.names;
	}

	void PatternInstruments::put(Settings &settings, int module, const ModulePart &part)
	{
		const auto &places = InstrumentKnobs::of(module);
		const auto &defs = ParameterRegistry::definitions();
		for (std::size_t i = 0; i < std::min(places.size(), part.values.size()); ++i)
			settings.values[defs[places[i]].id] = part.values[i];
	}

	Lineup PatternInstruments::shown(const SceneSound &sound)
	{
		Lineup lineup;
		for (int m = 0; m < NUM_MODULES; ++m)
			lineup.of[static_cast<std::size_t>(m)] = of(sound, m).shown;
		return lineup;
	}

	bool PatternInstruments::isPlain(const SceneSound &sound)
	{
		return std::all_of(sound.instruments.begin(), sound.instruments.end(), [](const auto &all) { return all.isPlain(); });
	}

	juce::String PatternInstruments::nameOf(const ModulePart &part)
	{
		const auto &suffixes = InstrumentKnobs::suffixes(); // in the order of the values
		const auto value = [&](const std::string &suffix)
		{
			const auto place = static_cast<std::size_t>(std::find(suffixes.begin(), suffixes.end(), suffix) - suffixes.begin());
			return place < part.values.size() ? part.values[place] : 0.0f;
		};
		if (static_cast<int>(value("geom")) == GEOM_OFF)
			return {};
		const auto &given = part.names.instrument;
		return given.name.isNotEmpty() && given.instrument == juce::String(ModuleInstrument::id(value)) ? given.name : juce::String(ModuleInstrument::name(value));
	}

	void PatternInstruments::show(SceneSound &sound, const Lineup &lineup)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			show(sound, m, lineup.number(m));
	}

	void PatternInstruments::show(SceneSound &sound, int module, int number)
	{
		auto &all = of(sound, module);
		if (all.shown == number)
			return;
		const auto found = all.others.find(number);
		auto coming = found != all.others.end() ? found->second : take(sound, module); // one that nobody holds: it goes on from what is there
		if (found != all.others.end())
			all.others.erase(found);
		all.others[all.shown] = take(sound, module);
		all.shown = static_cast<std::uint8_t>(number);
		put(sound, module, coming);
	}

	void PatternInstruments::turn(SceneSound &sound, int module, int number, std::size_t place, float value)
	{
		const int now = of(sound, module).shown;
		if (!find(sound, module, number))
			return;
		show(sound, module, number);
		sound.values[place] = value;
		show(sound, module, now);
	}

	bool PatternInstruments::needs(const ModuleInstruments &all, int number, unsigned written, int except)
	{
		for (int p = 0; p < SEQ_PATTERNS; ++p)
			if (p != except && all.number(p) == number && ((written >> p & 1u) != 0 || all.isSettled(p)))
				return true;
		return false;
	}

	int PatternInstruments::freeNumber(const ModuleInstruments &all, unsigned written, int except)
	{
		int number = 0;
		while (needs(all, number, written, except)) // there is one: the other patterns are fewer than the numbers
			++number;
		return number;
	}

	void PatternInstruments::sweep(ModuleInstruments &all)
	{
		for (auto it = all.others.begin(); it != all.others.end();)
			it = std::find(all.of.begin(), all.of.end(), it->first) == all.of.end() ? all.others.erase(it) : std::next(it);
	}

	void PatternInstruments::choose(SceneSound &now, const SceneSound &before, int module, int pattern, unsigned written)
	{
		auto &all = of(now, module);
		const int former = all.shown;
		all.settled = static_cast<std::uint8_t>(all.settled | 1u << pattern);
		all.of[static_cast<std::size_t>(pattern)] = static_cast<std::uint8_t>(former);
		if (!needs(all, former, written, pattern))
			return; // nobody else has it: it is this one that has become another
		const int number = freeNumber(all, written, pattern);
		all.others.erase(number);
		all.others[former] = take(before, module);
		all.of[static_cast<std::size_t>(pattern)] = all.shown = static_cast<std::uint8_t>(number);
		sweep(all);
	}

	void PatternInstruments::bring(SceneSound &sound, int module, int pattern, const ModulePart &part, unsigned written, int shared)
	{
		auto &all = of(sound, module);
		int number = -1;
		if (const auto still = find(sound, module, shared); still && needs(all, shared, written, pattern) && alike(sound, module, *still, part))
			number = shared;
		for (int n = 0; number < 0 && n < SEQ_PATTERNS; ++n)
			if (const auto one = find(sound, module, n); one && one->sameAs(part))
				number = n;
		if (number < 0)
		{
			number = freeNumber(all, written, pattern);
			if (number == all.shown)
				put(sound, module, part);
			else
				all.others[number] = part;
		}
		all.of[static_cast<std::size_t>(pattern)] = static_cast<std::uint8_t>(number);
		all.settled = static_cast<std::uint8_t>(all.settled | 1u << pattern);
		sweep(all);
	}

	void PatternInstruments::spread(SceneSound &sound, int module, int pattern)
	{
		auto &all = of(sound, module);
		show(sound, module, all.number(pattern));
		all = {};
	}

	void PatternInstruments::gather(SceneSound &sound, const Written &shown)
	{
		sound.instruments = {};
		for (int m = 0; m < NUM_MODULES; ++m)
			of(sound, m).settled |= shown[static_cast<std::size_t>(m)];
	}

	void PatternInstruments::restore(SceneSound &sound, const SceneSound &like, int module)
	{
		of(sound, module) = of(like, module);
		put(sound, module, take(like, module));
	}

	SceneSound PatternInstruments::told(SceneSound sound, const Written &written)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			const auto all = of(sound, m);
			ModuleInstruments same;
			std::array<int, SEQ_PATTERNS> numbers;
			numbers.fill(-1);
			std::map<int, ModulePart> parts;
			int next = 0;
			for (int p = 0; p < SEQ_PATTERNS; ++p)
			{
				if ((written[static_cast<std::size_t>(m)] >> p & 1u) == 0 && !all.isSettled(p))
					continue;
				auto &number = numbers[static_cast<std::size_t>(all.number(p))];
				if (number < 0)
					if (const auto part = find(sound, m, all.number(p)))
						parts[number = next++] = *part;
				same.of[static_cast<std::size_t>(p)] = static_cast<std::uint8_t>(std::max(0, number));
			}
			same.settled = all.settled;
			if (const auto first = parts.find(0); first != parts.end())
			{
				put(sound, m, first->second);
				parts.erase(first);
			}
			same.others = std::move(parts);
			of(sound, m) = std::move(same);
		}
		return sound;
	}
}
