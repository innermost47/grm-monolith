// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>
#include "models/window/ViewState.hpp"

namespace instrument
{
	// A project opened not long ago, as the home window tells it without reading its file.
	struct RecentProject
	{
		juce::File file;
		juce::Time opened;
		MainView view = MainView::Overview; // the one it was left on
		unsigned bodies = 0;				// the modules that have one, a bit each
	};
}
