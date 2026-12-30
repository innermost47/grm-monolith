// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "light/LightBoard.h"

namespace instrument::light
{
	// The ground a body is drawn on, alive with what the module sounds. Each pitch tints it in its own colour (PitchColour), as
	// much as it sounds: the low ones from the bottom, the high ones from the top, one melting into the next. At rest the modes
	// of the body are hardly seen, in the colour of the module.
	class WellLight
	{
	public:
		WellLight(const LightBoard::Module &light, juce::Colour well, juce::Colour module) : light(light), well(well), module(module) {}
		void paint(juce::Graphics &g, const juce::Path &ground) const;
		void paintGlow(juce::Graphics &g, juce::Point<float> centre, float radius) const; // of all it sounds, fading on a floor
		static void glow(juce::Graphics &g, juce::Point<float> centre, float radius, juce::Colour colour);
		juce::Colour at(float height) const; // of the ground, 0 at its bottom, 1 at its top
		static bool moves(const LightBoard::Module &light); // or stands still until something changes

	private:
		// What each pitch of place 0 to 1 gives, by share(place): how it covers the ground, as a colour and its opacity.
		template <typename Share> juce::Colour cover(Share share) const;

		const LightBoard::Module &light;
		const juce::Colour well, module;
	};
}
