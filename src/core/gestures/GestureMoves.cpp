// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/gestures/GestureMoves.h"
#include "core/gestures/KnobWriter.h"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	GestureMoves::GestureMoves(juce::AudioProcessorValueTreeState &s, int module, int slot)
		: state(s), own(module), prefix(ParameterRegistry::lfoPrefix(ParameterRegistry::modulePrefix(module), slot)) {}

	GestureRoute GestureMoves::at(int route) const
	{
		const auto read = [&](const char *base) { return state.getRawParameterValue(id(base, route))->load(); };
		return {gestures::moduleOf(juce::roundToInt(read(gestures::MODULE_ID)), own), juce::roundToInt(read(gestures::TARGET_ID)), read(gestures::AMOUNT_ID)};
	}

	std::vector<int> GestureMoves::taken() const
	{
		std::vector<int> found;
		for (int route = 0; route < gestures::ROUTES; ++route)
			if (at(route).target != LfoNone)
				found.push_back(route);
		return found;
	}

	int GestureMoves::find(int module, int target) const
	{
		for (const int route : taken())
			if (const auto held = at(route); held.module == module && held.target == target)
				return route;
		return -1;
	}

	bool GestureMoves::toggle(int module, int target)
	{
		if (const int held = find(module, target); held >= 0)
		{
			drop(held);
			return true;
		}
		for (int route = 0; route < gestures::ROUTES; ++route)
			if (at(route).target == LfoNone)
			{
				write(route, {module, target, 1.0});
				return true;
			}
		return false;
	}

	void GestureMoves::write(int route, const GestureRoute &wanted)
	{
		const KnobWriter knobs(state, prefix);
		knobs.place(juce::String(gestures::routeId(gestures::MODULE_ID, route)), gestures::choiceOf(wanted.module, own));
		knobs.place(juce::String(gestures::routeId(gestures::AMOUNT_ID, route)), wanted.amount);
		knobs.place(juce::String(gestures::routeId(gestures::TARGET_ID, route)), wanted.target);
	}
}
