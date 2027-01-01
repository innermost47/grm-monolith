// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/projects/Preferences.h"
#include "widgets/shell/WindowSize.h"
#include "widgets/home/HomeRows.h"

// How large the window is, and what it wears.
class HomeDisplay final : public HomeRows
{
public:
	HomeDisplay(const WindowSize &window, instrument::Preferences &preferences, bool &tips, std::function<void()> showLook);

private:
	void refresh();
	const WindowSize window;
	instrument::Preferences &kept;
	bool &tips; // of this window
	const std::function<void()> look;
};
