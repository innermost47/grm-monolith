// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/DroneMarks.h"
#include "PluginProcessor.h"
#include "core/drones/DroneConstants.hpp"
#include "core/drones/DroneSolver.h"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ParameterRegistry.h"

using namespace instrument;

namespace
{
	constexpr const char *BODY_ID = "geom";
}

DroneMarks::DroneMarks(UiContext &context) : ui(context), watch(context.state)
{
	for (int m = 0; m < NUM_MODULES; ++m)
	{
		const juce::String prefix(ParameterRegistry::modulePrefix(m));
		for (const auto *id : {drones::ON_ID, power::ID, BODY_ID})
			watch.add(prefix + id);
		for (int d = 0; d < DronePlay::MOST; ++d)
		{
			watch.add(prefix + drones::keyId(d));
			watch.add(prefix + drones::noteId(d));
		}
	}
	read();
}

void DroneMarks::read()
{
	byKey.fill(NOBODY);
	byNote.fill(NOBODY);
	for (int m = 0; m < NUM_MODULES; ++m)
	{
		const auto prefix = ParameterRegistry::modulePrefix(m);
		const auto value = [&](const std::string &id) { return ui.state.getRawParameterValue(prefix + id)->load(); };
		Settings settings;
		settings.values[prefix + drones::ON_ID] = value(drones::ON_ID);
		for (int d = 0; d < DronePlay::MOST; ++d)
			for (const auto &id : {drones::keyId(d), drones::noteId(d)})
				settings.values[prefix + id] = value(id);
		auto &play = plays[static_cast<std::size_t>(m)];
		play = DroneSolver::read(settings, prefix);
		play.on &= power::soundingBody(value(power::ID), juce::roundToInt(value(BODY_ID))) != GEOM_OFF;
		for (const auto &one : play.notes)
			if (play.on && one.there())
			{
				byNote[static_cast<std::size_t>(one.note)] = m;
				if (one.key >= 0)
					byKey[static_cast<std::size_t>(one.key)] = m;
			}
	}
}

bool DroneMarks::moved()
{
	bool changed = watch.moved();
	if (changed)
		read();
	for (int m = 0; m < NUM_MODULES; ++m)
	{
		const unsigned now = ui.processor.dronesOf(m);
		changed |= std::exchange(sounding[static_cast<std::size_t>(m)], now) != now;
	}
	return changed;
}

bool DroneMarks::sounds(int key) const
{
	const int m = moduleOfKey(key);
	if (m == NOBODY)
		return false;
	const auto &play = plays[static_cast<std::size_t>(m)];
	for (std::size_t d = 0; d < play.notes.size(); ++d)
		if (play.notes[d].key == key && (sounding[static_cast<std::size_t>(m)] >> d & 1u) != 0)
			return true;
	return false;
}
