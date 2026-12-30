// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/StringsPage.h"
#include "core/engine/CoreConstants.hpp"
#include "core/piano/HammerConstants.hpp"
#include "core/strings/bridge/StringBridgeConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/strings/StringSet.hpp"

StringsPage::StringsPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	section("Strings");
	course = &menu(std::make_unique<StringCourseMenu>(ui, module), "String played", "Strings count from the bass");
	top = &menu("string_bridge", "Top of the bridge", "What a string meets there: a flat edge, or the gentle curve of a jawari it wraps on");
	top->nameOf = [this](int choice) -> juce::String
	{
		if (!watcher.hasBody())
			return choice == instrument::FollowStringSet ? "As the strings are built" : instrument::bridge::NAMES[choice];
		return choice == instrument::FollowStringSet ? "As its bridge is made" : choice == instrument::FixedBridge ? "Flat edge" : choice == instrument::JawariBridge ? "Jawari" : instrument::bridge::NAMES[choice];
	};
	// The plate and the air of the old guitar bridge are those of the body, once there is one.
	top->isHeard = [this](int choice) { return !watcher.hasBody() || choice <= instrument::FixedBridge || choice == instrument::JawariBridge; };
	tool = &menu(instrument::hammer::TOOL_ID, "Struck with", "A hard ball, or the felt hammer a piano has for the same note, whatever the strings");
	thread = &menu(instrument::bridge::THREAD_ID, "Thread under the string", "The cotton thread of a jawari bridge");
	drone = &toggle(instrument::AUTO_TANPURA_ID, "Plays by itself", "The tanpura plays its four strings in turn while the transport runs, or when its lane in the sequencer is started");
	section("Piano");
	table = {&toggle("lid_closed", "Lid closed"), &toggle("player_side", "Player's side", "Listen from the player's side"), &toggle("board_solo", "Board only", "Hear only the soundboard, below 2.5 kHz")};
	section("The string itself");
	knobs({"size", "thickness", "tension", instrument::bridge::CURVE_ID, "loss", "tilt", "detune"});
	refresh();
}

void StringsPage::refresh()
{
	const bool strike = watcher.exciter() == instrument::ExciterStrike, piano = watcher.isPiano(), named = watcher.stringSet() == instrument::PianoStrings;
	const bool pulled = instrument::courses::pulledLayout(static_cast<instrument::StringSet>(watcher.stringSet()));
	say(0, piano ? "Eighty-eight keys, one to three strings each, as long and as tight as on a grand piano. The Piano knob says how far they are from a plain string."
		 : strike ? "Strings count from the bass. Piano above zero takes over the strings and the bridge; its hammer alone can strike the others."
		 : pulled ? "Strings count from the bass. The frets are high: in per-string legato, a key pressed over another pulls the string, within its reach."
				  : "Strings count from the bass.");
	if (std::exchange(strings, watcher.stringSet()) != watcher.stringSet())
		course->setLayout(strings);
	show(*drone, strings == instrument::Tanpura);
	show(*course, !piano && !named);
	show(*tool, strike && !piano);
	for (auto *part : {top, thread})
		show(*part, !piano || watcher.hasBody()); // its own table is the one of a piano, bridge included
	top->refresh();
	for (auto *part : table)
		show(*part, piano && !watcher.hasBody()); // nothing else has that table
	refreshKnobs();
	repaint();
}
