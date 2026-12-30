// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <JuceHeader.h>
#include "core/engine/CoreConstants.hpp"

// Where the modules stand when they are drawn around each other.
namespace ModuleCircle
{
	// Around an oval, the first one at the top left: four of them stand at the corners.
	inline juce::Point<float> place(juce::Rectangle<float> area, int module)
	{
		constexpr float TURN = juce::MathConstants<float>::twoPi;
		constexpr bool CORNERS = instrument::NUM_MODULES == 4;
		const int order = CORNERS && module >= 2 ? 5 - module : module;
		const float angle = -0.375f * TURN + TURN * static_cast<float>(order) / static_cast<float>(instrument::NUM_MODULES);
		const float reach = CORNERS ? 0.7071f : 0.5f;
		return {area.getCentreX() + area.getWidth() * reach * std::cos(angle), area.getCentreY() + area.getHeight() * reach * std::sin(angle)};
	}
}
