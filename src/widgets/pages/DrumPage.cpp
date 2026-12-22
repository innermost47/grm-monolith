// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "DrumPage.h"
#include "../../PluginProcessor.h"
#include "../../models/DrumId.hpp"

DrumPage::DrumPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	section("Strokes");
	auto keys = std::make_unique<DrumKeyboard>([&processor = ui.processor, m] { return processor.takeStrokes(m); });
	keyboard = keys.get();
	fill(std::move(keys), 130, 300);
	section("The head");
	knobs({"size", "thickness", "tension", "pos", "force", "hardness"});
	refresh();
}

void DrumPage::refresh()
{
	const int drum = watcher.drum();
	const bool strokes = drum != instrument::DrumFree && !watcher.followsNotes();
	say(0, strokes ? "Each key is a stroke, the same in every octave. Both hands share one head: a muted stroke stops it."
		   : drum == instrument::DrumFree ? "The keys play notes on a head tuned to each of them. Pick a drum under the picture to play its strokes."
										  : "The module follows the notes: the keys play them with the drum's open stroke.");
	keyboard->setDrum(drum, strokes);
	refreshKnobs();
}
