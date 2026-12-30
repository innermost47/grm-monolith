// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/gestures/GesturePlan.hpp"
#include "models/gestures/LfoParams.hpp"

namespace instrument
{
	// Who moves what, over all the modules: a knob follows one gesture, and gestures never move each other in a circle.
	// The voices, the knobs of the window and the list of what a gesture can take all read the same routing.
	class GestureRouting
	{
	public:
		using Gestures = std::array<LfoParams, GesturePlan::GESTURES>;

		// Of two routes to the same knob (host automation), the first gesture keeps it.
		explicit GestureRouting(const Gestures &gestures);

		// Whether this gesture could move it.
		bool available(int gesture, int module, int target) const;
		int owner(int module, int target) const { return sourceOf(module, target).gesture; } // the gesture that moves it, -1
		// For the modules that are on: the others make no gesture.
		GesturePlan plan(const std::array<bool, NUM_MODULES> &on) const;

	private:
		const GesturePlan::Source &sourceOf(int module, int target) const { return sources[static_cast<std::size_t>(module)][static_cast<std::size_t>(target)]; }
		const GesturePlan::Source &paceOf(int gesture) const { return sourceOf(gesture / LFOS_PER_MODULE, LfoRateBase + gesture % LFOS_PER_MODULE); }
		const GesturePlan::Source &reachOf(int gesture) const { return sourceOf(gesture / LFOS_PER_MODULE, LfoDepthBase + gesture % LFOS_PER_MODULE); }
		bool follows(int gesture, int leader) const; // directly or through others

		std::array<std::array<GesturePlan::Source, LFO_TARGET_COUNT>, NUM_MODULES> sources;
		std::array<bool, GesturePlan::GESTURES> aims{};
	};
}
