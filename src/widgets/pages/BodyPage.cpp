// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/BodyPage.h"
#include "core/bodies/BodyConstants.hpp"
#include "widgets/knobs/KnobTexts.h"
#include "widgets/bodies/ResponseView.h"

BodyPage::BodyPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	namespace body = instrument::body;
	section("Body", 3);
	kind = &menu(std::make_unique<InstrumentMenu>(ui, module, body::KIND_ID), "Body", "Picking one builds it as its makers do: every size still turns afterwards");
	wood = &menu(std::make_unique<InstrumentMenu>(ui, module, body::WOOD_ID), "Table", "What the table is made of: a wood, its grain along the strings, or a stretched skin");
	carrier = &menu(std::make_unique<InstrumentMenu>(ui, module, body::CARRIER_ID), "Bridge", "What the strings stand on: its weight, its feet and its top. As built, the one that comes with the body.");
	section("Table");
	knobs({body::WIDTH_ID, body::THICKNESS_ID, body::ARCH_ID, body::TENSION_ID, body::HOLE_ID});
	section("Bowl, bridge and ear");
	knobs({body::DEPTH_ID, body::BRIDGE_ID, body::SEAT_ID, body::LISTEN_ID, "pickup"});
	dial(body::LISTEN_ID).setText(knobTexts::bodyListen);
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
		   : watcher.isPiano() ? "A piano stands on its own table until another body is picked. Its strings then push that one instead."
							   : "Without a body, the string is heard by a pickup, as on an electric instrument.");
	kind->refresh();
	for (auto *part : {wood, carrier})
		show(*part, built);
	show(*response, built);
	refreshKnobs();
	repaint();
}
