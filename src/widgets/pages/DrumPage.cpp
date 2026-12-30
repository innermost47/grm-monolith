// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/DrumPage.h"
#include "PluginProcessor.h"
#include "models/drums/DrumId.hpp"
#include "models/bodies/ExciterType.hpp"

DrumPage::DrumPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	section("Strokes");
	auto meaning = std::make_unique<DrumKeys>(ui, watched, m);
	keys = meaning.get();
	lead(std::move(meaning), DrumKeys::WIDTH, DrumKeys::HEIGHT);
	auto board = std::make_unique<PadBoard>(ui, m);
	pads = board.get();
	fill(std::move(board), 200, 380);
	section("The head");
	knobs({"size", "thickness", "tension", "pos", "force", "hardness"});
	refresh();
}

void DrumPage::refresh()
{
	const int drum = watcher.drum();
	const bool strokes = drum != instrument::DrumFree && !watcher.followsNotes();
	keys->refresh();
	show(*keys, watcher.exciter() == instrument::ExciterStrike || drum != instrument::DrumFree);
	say(0, strokes ? "Sixteen pads from C1, and the keys of every other octave play the first twelve. Both hands share one head: a muted stroke stops it."
		   : drum > instrument::DrumZones ? "The module follows the notes: the keys play them with the drum's open stroke."
										  : "The keys play notes on a head tuned to each of them. As pads, they strike it from its centre to its rim.");
	show(*pads, strokes);
	refreshKnobs();
}
