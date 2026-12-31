// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/DronesPage.h"
#include "core/drones/DroneConstants.hpp"

DronesPage::DronesPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	using namespace instrument;
	section("Drones");
	start = &menu(drones::START_ID, "They enter", "From their keys: each key starts its drone, and stops it when pressed again. With the playing: they enter with the first note of the other modules, and their keys still start and stop them.");
	after = &knob(drones::AFTER_ID, "Hold on", "How long they go on once nobody plays over them any more");
	strength = &knob(drones::STRENGTH_ID, "Strength", "How hard they are blown, bowed or sung. The mixer sets how loud they are.");
	after->keepValue();
	strength->keepValue();
	toggle(drones::ON_ID, "Holds the drones", "This module holds notes under the melody of the others. The keyboard then plays only the keys below on it.");
	section("Each drone: its key, then its note", 4);
	for (int d = 0; d < DronePlay::MOST; ++d)
	{
		const auto place = static_cast<std::size_t>(d);
		const juce::String number(d + 1);
		keys[place] = &menu(drones::keyId(d), "Key " + number, "The key that starts this drone, and stops it; it plays nothing else. None: it only enters with the playing.");
		notes[place] = &menu(drones::noteId(d), "Note " + number, "The note it holds. None: there is no such drone.");
		for (auto *list : {keys[place], notes[place]})
			list->setPitches(1);
		follow(drones::noteId(d));
	}
	follow(drones::ON_ID);
	follow(drones::START_ID);
	refresh();
}

void DronesPage::refresh()
{
	using namespace instrument;
	const bool on = read(drones::ON_ID) != 0;
	start->setEnabled(on);
	after->setEnabled(on && read(drones::START_ID) == drones::WithPlaying);
	strength->setEnabled(on);
	for (int d = 0; d < DronePlay::MOST; ++d)
	{
		const auto place = static_cast<std::size_t>(d);
		notes[place]->setEnabled(on);
		keys[place]->setEnabled(on && read(drones::noteId(d)) != 0);
	}
	repaint();
}
