// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/ChikariPage.h"
#include "widgets/pages/SitarSection.h"

using namespace instrument;

namespace
{
	constexpr int GESTURES = sitar::ROW - 2; // the last two of the row belong to the tarab
}

ChikariPage::ChikariPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	keys = std::make_unique<SitarKeySet>(ui, prefix, [this] { for (auto *menu : menus) menu->refreshKey(); });
	section("Chikari", 3);
	say(0, "Open strings of the rhythm. A soft stroke catches only the upper Sa, a harder one reaches the lower strings. Their Sa and their raga are those of the tarab.");
	toggle(chikari::ENABLE_ID, "Heard");
	toggle(chikari::PA_ID, "Lower Pa", "The lower Pa, when the raga has one");
	section("Keys that strike them", 3);
	for (int i = 0; i < GESTURES; ++i)
		menus.push_back(&menu(std::make_unique<SitarKeyMenu>(ui, module, *keys, i), sitar::label(i)));
	button("Usual keys", [this] { keys->reset(0, GESTURES); });
	section({});
	fill(std::make_unique<SitarSection>(), 0, 170);
}
