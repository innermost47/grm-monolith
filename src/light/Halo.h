// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "LightBoard.h"

namespace instrument::light
{
	// A module as light, behind its body. Each pitch is a glow in its own colour (PitchColour), as bright as it sounds and the
	// wider the lower it is: a deep sound has a wide halo, a thin one is all core, and the overtones meet at the centre. At rest
	// the modes of the body glow faintly, in the colour of the module. Every stroke sends a ring away.
	class Halo
	{
	public:
		Halo(const LightBoard::Module &light, juce::Colour module) : light(light), module(module) {}
		void paint(juce::Graphics &g, juce::Point<float> centre, float radius) const;
		static bool moves(const LightBoard::Module &light); // or stands still until something changes

	private:
		const LightBoard::Module &light;
		const juce::Colour module;
	};
}
