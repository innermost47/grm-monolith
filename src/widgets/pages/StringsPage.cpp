// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "StringsPage.h"
#include "../../core/CoreConstants.hpp"
#include "../../core/StringBridgeConstants.hpp"
#include "../../models/ExciterType.hpp"
#include "../../models/StringSet.hpp"

StringsPage::StringsPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	section("Strings");
	course = &menu(std::make_unique<StringCourseMenu>(ui, module), "String played", "Strings count from the bass");
	menu("string_bridge", "Bridge");
	menu(instrument::bridge::THREAD_ID, "Thread under the string", "The cotton thread of a jawari bridge");
	drone = &toggle(instrument::AUTO_TANPURA_ID, "Plays by itself", "The tanpura plays its four strings in turn while the transport runs, or when its lane in the sequencer is started");
	section("Piano");
	piano = {&toggle("lid_closed", "Lid closed"), &toggle("player_side", "Player's side", "Listen from the player's side"), &toggle("board_solo", "Board only", "Hear only the soundboard, below 2.5 kHz")};
	section("The string itself");
	knobs({"size", "thickness", "tension", instrument::bridge::CURVE_ID, "loss", "tilt", "detune"});
	refresh();
}

void StringsPage::refresh()
{
	const bool strike = watcher.exciter() == instrument::ExciterStrike;
	say(0, strike ? "Strings count from the bass. Piano above zero takes over the strings and the bridge."
				  : "Strings count from the bass. On a sitar, overlapping keys in per-string legato pull a stopped string within its reach.");
	if (std::exchange(strings, watcher.stringSet()) != watcher.stringSet())
		course->setLayout(strings);
	show(*drone, strings == instrument::Tanpura);
	for (auto *part : piano)
		show(*part, strike);
	refreshKnobs();
	repaint();
}
