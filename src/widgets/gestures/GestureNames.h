// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/modules/ParameterRegistry.h"
#include "models/window/ChoiceIconSet.hpp"
#include "models/gestures/GestureRoute.hpp"
#include "widgets/modules/ModuleViews.h"

// How the window names what a gesture moves.
namespace gestureNames
{
	inline bool isGesture(int target) { return target >= instrument::LfoRateBase && target < instrument::LfoDistance; }

	// As its own module calls it.
	inline juce::String knob(const ModuleViews &modules, int module, int target)
	{
		if (target == instrument::LfoNone)
			return "Nothing";
		if (target == instrument::LfoDistance)
			return "Distance";
		if (isGesture(target))
			return "Gesture " + juce::String(1 + (target - instrument::LfoRateBase) % instrument::LFOS_PER_MODULE) + (target < instrument::LfoDepthBase ? " pace" : " reach");
		return modules.of(module).view(instrument::ParameterRegistry::lfoTargetSuffix(target)).label;
	}

	// As the module `from` calls it: another module is named first.
	inline juce::String route(const ModuleViews &modules, int from, const instrument::GestureRoute &route)
	{
		const auto name = knob(modules, route.module, route.target);
		if (route.module == from || route.target == instrument::LfoNone)
			return name;
		return juce::String(instrument::MODULE_NAMES[route.module]) + " " + name.substring(0, 1).toLowerCase() + name.substring(1);
	}

	inline std::string icon(const ModuleViews &modules, int module, int target)
	{
		if (target == instrument::LfoNone)
			return "target-none.svg";
		if (target == instrument::LfoDistance)
			return "target-size.svg";
		return isGesture(target) ? "wave-sine.svg" : ui::targetIcon(modules.of(module).view(instrument::ParameterRegistry::lfoTargetSuffix(target)).meaning);
	}

	inline juce::String signedShare(double share)
	{
		const int percent = juce::roundToInt(100.0 * share);
		return (percent > 0 ? "+" : "") + juce::String(percent) + " %";
	}
}
