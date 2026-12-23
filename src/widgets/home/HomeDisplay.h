// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../WindowSize.h"
#include "HomeRows.h"

// How large the window is, and what it wears.
class HomeDisplay final : public HomeRows
{
public:
	HomeDisplay(const WindowSize &window, std::function<void()> showLook);

private:
	void refresh();
	const WindowSize window;
	const std::function<void()> look;
};
