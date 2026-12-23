// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "BodyPage.h"
#include "../../core/BodyConstants.hpp"
#include "../ResponseView.h"

BodyPage::BodyPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	namespace body = instrument::body;
	section("Body");
	menu(std::make_unique<InstrumentMenu>(ui, module, body::KIND_ID), "Body", "Picking one builds it as its makers do: every size still turns afterwards");
	wood = &menu(body::WOOD_ID, "Table", "What the table is made of, its grain along the strings");
	section("Table");
	knobs({body::WIDTH_ID, body::THICKNESS_ID, body::ARCH_ID, body::TENSION_ID, body::HOLE_ID});
	section("Bowl, bridge and ear");
	knobs({body::DEPTH_ID, body::BRIDGE_ID, body::SEAT_ID, body::LISTEN_ID, "pickup"});
	dial(body::LISTEN_ID).setText([](double share) { return share <= 0.0 ? juce::String("String") : share >= 1.0 ? juce::String("Body") : juce::String(juce::roundToInt(100.0 * share)) + " % body"; });
	section("What it sends");
	auto view = std::make_unique<ResponseView>(ui, module);
	response = view.get();
	fill(std::move(view), 60, 260);
	refresh();
}

void BodyPage::refresh()
{
	const bool built = watcher.hasBody();
	say(0, built ? "The strings push the bridge, the bridge moves the table, and the table sends the sound. All of them can be pulled in the drawing too."
				 : "Without a body, the string is heard by a pickup, as on an electric instrument.");
	show(*wood, built);
	show(*response, built);
	refreshKnobs();
	repaint();
}
