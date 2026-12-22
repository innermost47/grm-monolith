// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/CoreConstants.hpp"
#include "models/Look.hpp"

namespace instrument
{
	enum class MainView { Overview, Focus, Stage, Gestures, Room, Count }; // saved with the session: new ones at the end
	enum class FocusSide { Gestures, Breath, Listens, Count };

	// What the window shows, kept with the session: closing the window, the host's project or the Standalone finds it again.
	// Written by the interface, read by whichever thread saves the session.
	struct ViewState
	{
		std::atomic<int> view{static_cast<int>(MainView::Overview)};
		std::atomic<bool> sequencer{true}, keyboard{false}, mixer{false}; // docked under the view
		std::atomic<int> module{0};		// the one Focus shows
		std::atomic<int> side{static_cast<int>(FocusSide::Gestures)};
		std::array<std::atomic<int>, NUM_MODULES> gesture{}; // the selected gesture of each module
		Look look;

		MainView shown() const { return static_cast<MainView>(view.load()); }
	};
}
