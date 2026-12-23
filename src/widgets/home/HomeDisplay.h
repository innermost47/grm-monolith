// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../../core/Preferences.h"
#include "../WindowSize.h"
#include "HomeRows.h"

// How large the window is, and what it wears.
class HomeDisplay final : public HomeRows
{
public:
	HomeDisplay(const WindowSize &window, instrument::Preferences &preferences, std::function<void()> showLook);

private:
	void refresh();
	const WindowSize window;
	instrument::Preferences &kept;
	const std::function<void()> look;
};
