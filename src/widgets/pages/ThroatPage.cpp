// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/ThroatPage.h"
#include "core/winds/VocalConstants.hpp"

ThroatPage::ThroatPage(UiContext &context, ModuleControlWatcher &watched, int m) : SettingsPage(context, watched, m)
{
	using namespace instrument::vocal;
	section("The body around");
	say(0, "The colour of the voice. Larynx Width: a narrow tube over the folds rings, a wide one is dark. Soft Flesh: walls that give way, from bone to jelly. Chest: what comes out by the ribs.");
	knobs({LARYNX_ID, THROAT_WIDTH_ID, SOFTNESS_ID, CHEST_ID, RING_ID});
	section("The vocal folds", 2, 7);
	say(1, "A person has one pair, of flesh. More pairs beat side by side, Pair Spread apart. Density, Damping and Hardness: what they are made of, from a light skin to heavy rubber. Tremble: their nerves.");
	menu(PAIRS_ID, "Pairs of folds");
	knobs({SPREAD_ID, DENSITY_ID, DAMPING_ID, HARDNESS_ID, FOLDS_ID, WEIGHT_ID, TREMBLE_ID});
	refresh();
}
