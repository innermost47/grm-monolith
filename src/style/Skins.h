// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/window/Look.hpp"
#include "models/drums/Skin.hpp"

// The skins a project can wear, in the order of SkinId. Every colour is read from the one worn (ui::palette, ui::moduleColour):
// a new skin is one more entry in the list. All windows live on the message thread and each has its own look, so a window wears
// its own before it draws, tells a frame or takes a click.
class Skins
{
public:
	static const std::vector<ui::Skin> &all();
	static const ui::Skin &current();
	static const ui::Skin &ofModule(int module);
	static void wear(const instrument::LookValues &look);
	static int id(); // SkinId of the current one
};
