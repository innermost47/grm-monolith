// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/window/ViewState.hpp"

namespace instrument
{
	// One stop of the first visit: what is lit in the real window, and what is said of it.
	struct VisitScene
	{
		const char *title, *text;
		MainView view = MainView::Overview;
		const char *lit = nullptr; // the name of what is lit, '*' for the module shown; none: the whole window rests in the dark
		bool touch = false;		   // a hand can reach it
		bool heard = false;		   // its module can be played from there
	};
}
